/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Regresi jalur syscall dari thread aktif yang terverifikasi.
 */
import assert from 'node:assert/strict';
import { ProcessManager } from '../../src/runtime/os/process/manager.js';
import { ProcessState, ThreadState } from '../../src/runtime/os/process/types.js';
import { Thread } from '../../src/runtime/os/process/thread.js';
import { KernelScheduler } from '../../src/runtime/os/scheduler/kernel-scheduler.js';
import { SyscallDispatcher } from '../../src/runtime/os/syscall/syscall-dispatcher.js';
import { SyscallTable } from '../../src/runtime/os/syscall/syscall-table.js';
import { SyscallNumber, SyscallError } from '../../src/runtime/os/syscall/index.js';
import { dispatchSyscallFromActiveThread } from '../../src/runtime/os/syscall/trusted-dispatch.js';

function registers(number: bigint) {
  return {
    rax: number, rbx: 0n, rcx: 0n, rdx: 0n, rsi: 0n, rdi: 0n, rbp: 0n, rsp: 0n,
    r8: 0n, r9: 0n, r10: 0n, r11: 0n, r12: 0n, r13: 0n, r14: 0n, r15: 0n,
    rip: 0n, rflags: 0n, cs: 0x23, ss: 0x1b,
  };
}

async function main() {
  const manager = new ProcessManager();
  const process = manager.process_create('uji-syscall-aktif');
  assert.equal(manager.process_start(process.pid), true);
  const thread = process.getAllThreads()[0];
  assert.ok(thread);
  const scheduler = new KernelScheduler();
  scheduler.addThread(thread);
  assert.equal(scheduler.schedule(), thread);
  process.state = ProcessState.RUNNING;

  const dispatcher = new SyscallDispatcher(new SyscallTable());
  const regs = registers(BigInt(SyscallNumber.PROCESS_ID));
  assert.equal(
    await dispatchSyscallFromActiveThread(dispatcher, scheduler, manager, regs),
    BigInt(process.pid),
  );
  assert.equal(regs.rax, BigInt(process.pid));

  // TCB yang hanya mengaku memiliki PID/TID sama tidak boleh lolos.
  const forgedScheduler = new KernelScheduler();
  const forgedThread = new Thread(thread.tid, thread.pid, 0n, undefined, undefined, 3, true);
  forgedThread.state = ThreadState.READY;
  forgedScheduler.addThread(forgedThread);
  forgedScheduler.schedule();
  const forgedRegs = registers(BigInt(SyscallNumber.PROCESS_ID));
  assert.equal(
    await dispatchSyscallFromActiveThread(dispatcher, forgedScheduler, manager, forgedRegs),
    BigInt(SyscallError.K_ESRCH),
  );
  assert.equal(forgedRegs.rax, BigInt(SyscallError.K_ESRCH));

  // Tidak ada thread aktif berarti tidak ada konteks syscall yang dapat dibuat.
  const idleRegs = registers(BigInt(SyscallNumber.PROCESS_ID));
  assert.equal(
    await dispatchSyscallFromActiveThread(dispatcher, new KernelScheduler(), manager, idleRegs),
    BigInt(SyscallError.K_ESRCH),
  );
  console.log('Syscall aktif: 3 skenario lulus');
}

void main().catch((error) => {
  console.error(error);
  process.exitCode = 1;
});
