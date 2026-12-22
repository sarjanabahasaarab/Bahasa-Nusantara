/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA OS - Process & Thread Lifecycle Manager
 * Target Milestone: Phase 50 (v0.50.0)
 */

import { Process } from './process';
import { Thread } from './thread';
import { ProcessID, ProcessState, ThreadID, ThreadState } from './types';
import { AddressSpace } from '../memory/address-space';

import type { SyscallContext, SyscallFileOperations } from '../syscall/types';
import type { ProcessCapability } from '../security/process-capabilities';
import { buatOtoritasKapabilitasKernelNASV1, type IdentitasGenerasiProsesNASV1 } from '../security/kernel-process-capability-authority';

export class ProcessManager {
  private static instance?: ProcessManager;
  private readonly processes: Map<ProcessID, Process> = new Map();
  private readonly waitingParents: Map<ProcessID, ((code: number) => void)[]> = new Map();
  private readonly capabilityAuthority = buatOtoritasKapabilitasKernelNASV1();
  private readonly processGenerations = new Map<ProcessID, IdentitasGenerasiProsesNASV1>();
  private nextProcessGeneration = 1;
  private syscallFileOperationsProvider?: (pid: ProcessID) => SyscallFileOperations | null;
  private readonly processExitHooks = new Set<(pid: ProcessID) => void>();

  constructor(private readonly currentProcessId: () => ProcessID | null = () => null) {
    this.initKernelProcess();
  }

  public static getInstance(): ProcessManager {
    if (!this.instance) {
      // Singleton global tidak memiliki provider CPU-local; semua grant tetap ditolak (fail-closed).
      // Runtime yang memakai scheduler harus menyuntikkan provider pada instance yang dibuat di composition root.
      this.instance = new ProcessManager();
    }
    return this.instance;
  }

  public static resetInstance(): void {
    this.instance = undefined;
    Process.resetPidCounter();
  }

  private initKernelProcess(): void {
    // PID 0: Kernel Idle / System Process
    const kernelProc = new Process(0, 'kernel_system', undefined, true, 0);
    kernelProc.state = ProcessState.RUNNING;
    // Idle kernel thread memakai prioritas terendah agar tidak men-starve proses siap.
    kernelProc.createThread(0n, 1, false);
    this.processes.set(0, kernelProc);
  }

  /** Daftarkan pembersih resource kernel yang dipanggil saat proses berakhir. */
  public register_process_exit_hook(hook: (pid: ProcessID) => void): () => void {
    this.processExitHooks.add(hook);
    return () => this.processExitHooks.delete(hook);
  }

  private notifyProcessExit(pid: ProcessID): void {
    for (const hook of this.processExitHooks) {
      try { hook(pid); } catch { /* Hook tidak boleh menggagalkan terminasi proses. */ }
    }
  }

  /**
   * Membuat proses baru (process_create)
   */
  public process_create(
    name: string,
    parentPid: ProcessID = 0,
    isKernelProcess: boolean = false,
    addressSpace?: AddressSpace
  ): Process {
    if (isKernelProcess) {
      throw new Error('Proses kernel hanya dapat dibuat oleh jalur bootstrap kernel.');
    }
    const proc = new Process(
      undefined,
      name,
      addressSpace ?? new AddressSpace(),
      false,
      parentPid
    );
    this.processes.set(proc.pid, proc);
    const identitas = Object.freeze({ pid: proc.pid, generasi: `nas-proc-${proc.pid}-${this.nextProcessGeneration++}` });
    if (!this.capabilityAuthority.kontrolKernel.daftarkanProses(identitas)) {
      this.processes.delete(proc.pid);
      throw new Error('Gagal mendaftarkan generasi proses pada otoritas kapabilitas kernel.');
    }
    this.processGenerations.set(proc.pid, identitas);
    return proc;
  }

  /**
   * Menandai proses siap dijalankan (process_start)
   */
  public process_start(pid: ProcessID): boolean {
    const proc = this.processes.get(pid);
    if (!proc || proc.state === ProcessState.TERMINATED) {
      return false;
    }
    // process_create intentionally allocates only a PCB. Starting a process
    // without an explicitly-created thread must materialize its initial user
    // thread before publishing READY, otherwise the scheduler receives no TCB.
    if (proc.getThreadCount() === 0) {
      proc.createThread(0n, 3, true);
    }
    proc.state = ProcessState.READY;
    for (const thread of proc.getAllThreads()) {
      if (thread.state === ThreadState.CREATED) {
        thread.state = ThreadState.READY;
      }
    }
    return true;
  }

  /**
   * Terminasi proses normal oleh dirinya sendiri (process_exit)
   */
  public process_exit(pid: ProcessID, exitCode: number = 0): void {
    const proc = this.processes.get(pid);
    if (!proc) return;

    this.notifyProcessExit(pid);
    this.akhiriOtoritasKapabilitas(pid);
    proc.terminate(exitCode);
    proc.state = ProcessState.ZOMBIE;

    // Notifikasi parent yang sedang menunggu
    const waiters = this.waitingParents.get(pid);
    if (waiters) {
      for (const cb of waiters) {
        cb(exitCode);
      }
      this.waitingParents.delete(pid);
      proc.state = ProcessState.TERMINATED;
    }
  }

  /**
   * Menunggu anak proses selesai (process_wait)
   */
  public async process_wait(pid: ProcessID): Promise<number> {
    const proc = this.processes.get(pid);
    if (!proc) {
      return -1;
    }

    if (proc.state === ProcessState.ZOMBIE || proc.state === ProcessState.TERMINATED) {
      proc.state = ProcessState.TERMINATED;
      return proc.exitCode;
    }

    return new Promise<number>((resolve) => {
      let list = this.waitingParents.get(pid);
      if (!list) {
        list = [];
        this.waitingParents.set(pid, list);
      }
      list.push((code) => resolve(code));
    });
  }

  /**
   * Terminasi paksa proses oleh kernel (process_terminate)
   */
  public process_terminate(pid: ProcessID, reason: string = 'SIGKILL'): boolean {
    if (pid === 0) {
      // Dilarang menghentikan kernel system process
      return false;
    }
    const proc = this.processes.get(pid);
    if (!proc) return false;

    this.notifyProcessExit(pid);
    this.akhiriOtoritasKapabilitas(pid);
    proc.terminate(-9);
    proc.state = ProcessState.TERMINATED;
    return true;
  }

  /** Mengakhiri generasi otoritas dan mencabut semua grant sebelum proses dilepas. */
  private akhiriOtoritasKapabilitas(pid: ProcessID): void {
    const identitas = this.processGenerations.get(pid);
    if (!identitas) return;
    this.capabilityAuthority.kontrolKernel.akhiriProses(identitas);
    this.processGenerations.delete(pid);
  }

  /**
   * Pencarian proses berdasarkan PID (process_lookup)
   */
  public process_lookup(pid: ProcessID): Process | undefined {
    return this.processes.get(pid);
  }

  /**
   * Membuat thread baru dalam proses (thread_create)
   */
  public thread_create(
    pid: ProcessID,
    entryPoint: bigint = 0n,
    priority: number = 3,
    isUserMode: boolean = true
  ): Thread | undefined {
    const proc = this.processes.get(pid);
    if (!proc || proc.state === ProcessState.TERMINATED) {
      return undefined;
    }
    return proc.createThread(entryPoint, priority, isUserMode);
  }

  /**
   * Menghentikan thread (thread_exit)
   */
  public thread_exit(tid: ThreadID): boolean {
    for (const proc of this.processes.values()) {
      const thread = proc.getThread(tid);
      if (thread) {
        thread.state = ThreadState.TERMINATED;
        return true;
      }
    }
    return false;
  }

  /**
   * Membangun konteks syscall dari PCB/TCB yang terdaftar.
   * Pemanggil tidak dapat menyisipkan AddressSpace milik proses lain atau
   * menaikkan hak akses: kedua nilai diturunkan dari proses terdaftar.
   */
  /**
   * Daftarkan penyedia backend berkas tepercaya dari composition root kernel.
   * Penyedia hanya dipanggil untuk PID yang sedang aktif menurut scheduler.
   */
  public register_syscall_file_operations_provider(
    provider: (pid: ProcessID) => SyscallFileOperations | null,
  ): () => void {
    this.syscallFileOperationsProvider = provider;
    return () => {
      if (this.syscallFileOperationsProvider === provider) this.syscallFileOperationsProvider = undefined;
    };
  }

  public createSyscallContext(pid: ProcessID, tid: ThreadID): SyscallContext | null {
    const process = this.processes.get(pid);
    if (!process || process.state === ProcessState.TERMINATED) return null;
    const thread = process.getThread(tid);
    if (!thread || thread.state === ThreadState.TERMINATED) return null;

    const identitas = this.processGenerations.get(process.pid);
    if (!identitas) return null;
    return {
      callingProcessId: process.pid,
      callingThreadId: thread.tid,
      isKernelCaller: process.isKernelProcess,
      addressSpace: process.addressSpace,
      hasCapability: (capability, resourcePath = '/') =>
        this.capabilityAuthority.pembaca.memiliki(
          identitas,
          capability as ProcessCapability,
          resourcePath,
        ),
      // Backend hanya disuntikkan pada konteks proses yang benar-benar aktif.
      ...(this.get_current_process_id() === pid && this.syscallFileOperationsProvider
        ? (() => {
            try { return { fileOperations: this.syscallFileOperationsProvider!(pid) ?? undefined }; }
            catch { return {}; }
          })()
        : {}),
    };
  }

  /** Token generasi proses yang tidak dapat ditebak/dipilih oleh ruang pengguna. */
  public get_process_generation(pid: ProcessID): string | null {
    return this.processGenerations.get(pid)?.generasi ?? null;
  }

  /** Validasi bahwa PID masih menunjuk generasi proses yang sama dan masih aktif. */
  public is_process_generation_active(pid: ProcessID, generation: string): boolean {
    if (typeof generation !== 'string' || generation.length === 0) return false;
    const process = this.processes.get(pid);
    const identity = this.processGenerations.get(pid);
    return !!process && process.state !== ProcessState.TERMINATED &&
      process.state !== ProcessState.ZOMBIE && identity?.generasi === generation;
  }

  public getAllProcesses(): Process[] {
    return Array.from(this.processes.values());
  }

  /**
   * Hanya konteks proses kernel yang dibaca dari provider tepercaya yang dapat memberi kapabilitas.
   * Tanpa provider identitas proses aktif, operasi ditolak (fail-closed).
   */
  public grant_capability(targetPid: ProcessID, capability: ProcessCapability, scope = '/'): boolean {
    let actorPid: ProcessID | null;
    try { actorPid = this.currentProcessId(); } catch { return false; }
    if (actorPid === null || !Number.isSafeInteger(actorPid) || actorPid < 0) return false;
    const actor = this.processes.get(actorPid);
    const target = this.processes.get(targetPid);
    if (!actor?.isKernelProcess || !target || target.state === ProcessState.TERMINATED || target.state === ProcessState.ZOMBIE) return false;
    const identitas = this.processGenerations.get(targetPid);
    return !!identitas && this.capabilityAuthority.kontrolKernel.berikan(identitas, capability, scope);
  }

  /** Pencabutan kapabilitas memakai identitas proses aktif dari provider tepercaya. */
  public revoke_capability(targetPid: ProcessID, capability: ProcessCapability, scope = '/'): boolean {
    let actorPid: ProcessID | null;
    try { actorPid = this.currentProcessId(); } catch { return false; }
    if (actorPid === null || !Number.isSafeInteger(actorPid) || actorPid < 0) return false;
    const actor = this.processes.get(actorPid);
    if (!actor?.isKernelProcess || !this.processes.has(targetPid)) return false;
    const identitas = this.processGenerations.get(targetPid);
    return !!identitas && this.capabilityAuthority.kontrolKernel.cabut(identitas, capability, scope);
  }

  /** Identitas proses aktif selalu dibaca dari provider kernel; tidak menerima PID dari pemanggil. */
  public get_current_process_id(): ProcessID | null {
    let pid: ProcessID | null;
    try { pid = this.currentProcessId(); } catch { return null; }
    if (pid === null || !Number.isSafeInteger(pid) || pid < 0) return null;
    const process = this.processes.get(pid);
    if (!process || process.state === ProcessState.TERMINATED || process.state === ProcessState.ZOMBIE) return null;
    return pid;
  }

  public has_current_capability(capability: ProcessCapability, resourcePath = '/'): boolean {
    const pid = this.get_current_process_id();
    return pid !== null && this.has_capability(pid, capability, resourcePath);
  }

  public has_capability(pid: ProcessID, capability: ProcessCapability, resourcePath = '/'): boolean {
    const process = this.processes.get(pid);
    if (!process || process.state === ProcessState.TERMINATED || process.state === ProcessState.ZOMBIE) return false;
    const identitas = this.processGenerations.get(pid);
    return !!identitas && this.capabilityAuthority.pembaca.memiliki(identitas, capability, resourcePath);
  }

  public getActiveProcessCount(): number {
    return Array.from(this.processes.values()).filter(
      (p) => p.state !== ProcessState.TERMINATED
    ).length;
  }
}
