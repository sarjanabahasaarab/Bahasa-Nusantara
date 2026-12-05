/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji regresi agar scheduler tidak menjadwalkan ulang thread yang telah dihentikan.
 */
import assert from 'node:assert/strict';
import { ProcessManager, KernelScheduler, ThreadState } from '../../src/runtime/os/index.js';

const manager = new ProcessManager();
const first = manager.process_create('thread-pertama');
const second = manager.process_create('thread-kedua');
assert.equal(manager.process_start(first.pid), true);
assert.equal(manager.process_start(second.pid), true);

const scheduler = new KernelScheduler();
const firstThread = first.getAllThreads()[0];
const secondThread = second.getAllThreads()[0];
scheduler.addThread(firstThread);
scheduler.addThread(secondThread);

assert.equal(scheduler.schedule(), firstThread);
assert.equal(firstThread.state, ThreadState.RUNNING);

// Thread kedua dihentikan ketika masih berada di ready queue.
assert.equal(manager.process_terminate(second.pid), true);
assert.equal(secondThread.state, ThreadState.TERMINATED);
assert.equal(scheduler.schedule(), firstThread);
assert.equal(secondThread.state, ThreadState.TERMINATED, 'thread queued yang dihentikan tidak boleh dihidupkan kembali');

// Thread aktif dihentikan ketika tidak ada thread runnable lain.
assert.equal(manager.process_terminate(first.pid), true);
assert.equal(scheduler.schedule(), null, 'scheduler harus masuk keadaan idle, bukan mempertahankan currentThread lama');
assert.equal(scheduler.getCurrentThread(), null);
assert.equal(scheduler.getThreadCount(), 0);

console.log('[LULUS] Uji lifecycle scheduler: thread terminated tidak dijadwalkan ulang.');
