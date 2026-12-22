/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA OS - Kernel Preemptive Scheduler
 * Target Milestone: Phase 48 (v0.48.0)
 */

import { SchedulingPolicy, SchedulerDiagnostics } from './types';
import { ReadyQueue } from './ready-queue';
import { Thread } from '../process/thread';
import { ThreadState } from '../process/types';
import { ContextSwitch } from '../process/context-switch';
import { GDT64Manager } from '../hal/gdt-tss';
import { KernelStackManager } from '../memory/kernel-stack-manager';

export class KernelScheduler {
  private readonly readyQueue: ReadyQueue = new ReadyQueue();
  private currentThread: Thread | null = null;
  private policy: SchedulingPolicy = SchedulingPolicy.PRIORITY_PREEMPTIVE;
  private totalSwitches: number = 0;
  private totalYields: number = 0;
  private idleTicks: number = 0;

  constructor(
    policy: SchedulingPolicy = SchedulingPolicy.PRIORITY_PREEMPTIVE,
    private readonly kernelStackManager?: KernelStackManager,
  ) {
    this.policy = policy;
  }

  public setPolicy(policy: SchedulingPolicy): void {
    this.policy = policy;
  }

  public getPolicy(): SchedulingPolicy {
    return this.policy;
  }

  public addThread(thread: Thread): void {
    this.readyQueue.enqueue(thread);
  }

  public getCurrentThread(): Thread | null {
    return this.currentThread;
  }

  public getProcessCount(): number {
    return this.readyQueue.getRunnableProcessCount(this.currentThread);
  }

  public getThreadCount(): number {
    return (this.currentThread?.state === ThreadState.RUNNING ? 1 : 0)
      + this.readyQueue.getRunnableThreadCount();
  }

  /**
   * Publikasikan thread terpilih sebagai thread aktif CPU.
   * RSP0 TSS harus selalu menunjuk stack kernel milik thread yang sedang
   * berjalan, sehingga transisi Ring 3 -> Ring 0 tidak memakai stack thread lain.
   * Ini memperbarui model TSS runtime; pemuatan TSS/MSR dan context switch native
   * tetap menjadi tanggung jawab jalur assembly/kernel bare-metal.
   */
  private activateThread(previous: Thread | null, next: Thread): void {
    // Jika backend pemetaan stack disediakan, pastikan semua halaman stack
    // sudah memiliki frame fisik supervisor sebelum TSS diarahkan ke stack ini.
    if (this.kernelStackManager && !this.kernelStackManager.getMapping(next.tid)) {
      try {
        this.kernelStackManager.mapThreadStack(next);
      } catch (error) {
        // schedule()/yield() dequeue the candidate before activation. Restore it
        // to READY and clear the stale current-thread pointer so a later retry
        // cannot lose the candidate or leave a READY thread marked as current.
        next.state = ThreadState.READY;
        this.readyQueue.enqueue(next);
        // The previous thread was enqueued by schedule()/yield() before the
        // candidate was selected. Since the context switch has not happened,
        // restore it as the running thread and remove its queued duplicate.
        if (previous && this.readyQueue.remove(previous)) {
          previous.state = ThreadState.RUNNING;
          this.currentThread = previous;
        } else {
          this.currentThread = null;
        }
        throw error;
      }
    }
    ContextSwitch.switchThreads(previous, next);
    GDT64Manager.getInstance().setKernelStack(next.kernelStackTop);
    this.currentThread = next;
    this.totalSwitches++;
  }

  public schedule(): Thread | null {
    const oldThread = this.currentThread;
    if (oldThread && oldThread.state === ThreadState.RUNNING) {
      oldThread.state = ThreadState.READY;
      this.readyQueue.enqueue(oldThread);
    }
    const nextThread = this.readyQueue.dequeue();
    if (nextThread) {
      this.activateThread(oldThread, nextThread);
    } else {
      this.currentThread = null;
    }
    return this.currentThread;
  }

  public yield(): boolean {
    this.totalYields++;
    if (!this.currentThread && this.readyQueue.isEmpty()) return false;

    const oldThread = this.currentThread;
    if (oldThread && oldThread.state === ThreadState.RUNNING) {
      oldThread.state = ThreadState.READY;
      this.readyQueue.enqueue(oldThread);
    }

    const nextThread = this.readyQueue.dequeue();
    if (nextThread) {
      this.activateThread(oldThread, nextThread);
      return true;
    } else {
      this.currentThread = null;
      return false;
    }
  }

  public tick(): void {
    if (!this.currentThread) {
      this.idleTicks++;
      // Coba jadwalkan thread berikutnya
      const next = this.readyQueue.dequeue();
      if (next) {
        this.activateThread(null, next);
      }
      return;
    }

    // Thread yang dihentikan tidak boleh terus menerima kuota CPU.
    if (this.currentThread.state !== ThreadState.RUNNING) {
      this.currentThread = null;
      this.tick();
      return;
    }

    this.currentThread.totalCpuTicks++;

    if (this.policy === SchedulingPolicy.COOPERATIVE) {
      return; // Tidak ada preemption otomatis pada mode kooperatif
    }

    // Preemption berdasarkan kuota time slice
    this.currentThread.quantumRemaining--;
    if (this.currentThread.quantumRemaining <= 0) {
      this.currentThread.quantumRemaining = this.currentThread.priority * 10;
      this.yield();
    }
  }

  public getDiagnostics(): SchedulerDiagnostics {
    return {
      totalSwitches: this.totalSwitches,
      totalYields: this.totalYields,
      readyThreadCount: this.readyQueue.getRunnableThreadCount(),
      idleTimeTicks: this.idleTicks,
      policy: this.policy,
    };
  }
}
