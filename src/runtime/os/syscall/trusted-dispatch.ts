/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Jalur syscall tepercaya dari thread yang benar-benar sedang dijalankan scheduler.
 * Jangan mengambil PID, TID, hak kernel, atau address space dari argumen pengguna.
 */
import { ProcessState, ThreadState } from '../process/types';
import type { ProcessManager } from '../process/manager';
import type { KernelScheduler } from '../scheduler/kernel-scheduler';
import type { RegisterContext } from '../abi/types';
import { SyscallDispatcher } from './syscall-dispatcher';
import { SyscallError } from './types';

/**
 * Dispatch syscall hanya jika thread aktif scheduler identik dengan TCB
 * yang terdaftar di ProcessManager dan PCB-nya masih RUNNING.
 *
 * API dispatch mentah tetap tersedia untuk pengujian unit tingkat rendah;
 * jalur integrasi runtime harus memakai fungsi ini.
 */
export async function dispatchSyscallFromActiveThread(
  dispatcher: SyscallDispatcher,
  scheduler: KernelScheduler,
  processManager: ProcessManager,
  registers: RegisterContext,
): Promise<bigint> {
  const thread = scheduler.getCurrentThread();
  if (!thread || thread.state !== ThreadState.RUNNING) {
    registers.rax = BigInt(SyscallError.K_ESRCH);
    return registers.rax;
  }

  const process = processManager.process_lookup(thread.pid);
  if (
    !process ||
    process.state !== ProcessState.RUNNING ||
    process.getThread(thread.tid) !== thread ||
    thread.pid !== process.pid
  ) {
    registers.rax = BigInt(SyscallError.K_ESRCH);
    return registers.rax;
  }

  // Identitas, hak kernel, dan address space dibangun ulang dari PCB/TCB.
  const context = processManager.createSyscallContext(process.pid, thread.tid);
  if (
    !context ||
    context.callingProcessId !== process.pid ||
    context.callingThreadId !== thread.tid ||
    context.isKernelCaller !== process.isKernelProcess ||
    context.addressSpace !== process.addressSpace
  ) {
    registers.rax = BigInt(SyscallError.K_ESRCH);
    return registers.rax;
  }

  return dispatcher.dispatchFromRegisters(registers, context);
}
