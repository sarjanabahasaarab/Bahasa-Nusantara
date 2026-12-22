import assert from 'node:assert/strict';
import { ProcessManager } from '../../src/runtime/os/process/manager.js';
import { SyscallDispatcher } from '../../src/runtime/os/syscall/syscall-dispatcher.js';
import { SyscallTable } from '../../src/runtime/os/syscall/syscall-table.js';
import { SyscallNumber } from '../../src/runtime/os/syscall/syscall-numbers.js';

const manager = new ProcessManager(() => 0);
const process = manager.process_create('fase-522-app');
manager.process_start(process.pid);
const thread = process.getAllThreads()[0];
assert.ok(thread);
const context = manager.createSyscallContext(process.pid, thread.tid);
assert.ok(context);
const dispatcher = new SyscallDispatcher(new SyscallTable());

assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_READ, [3n, 0n, 1n], context!), -1n);
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_WRITE, [3n, 0n, 1n], context!), -1n);
assert.equal(manager.grant_capability(process.pid, 'filesystem.read', '/'), true);
assert.equal(manager.grant_capability(process.pid, 'filesystem.write', '/'), true);
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_READ, [3n, 0n, 1n], context!), -14n);
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_WRITE, [3n, 0n, 1n], context!), -14n);
manager.process_exit(process.pid, 0);
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_READ, [3n, 0n, 1n], context!), -1n);
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_WRITE, [3n, 0n, 1n], context!), -1n);
console.log('[LULUS] Fase 522: syscall FILE_READ/FILE_WRITE tunduk pada kapabilitas generasi proses.');
