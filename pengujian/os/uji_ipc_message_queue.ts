/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji isolasi payload, routing, batas ukuran, dan hak akses antrean IPC.
 */
import assert from 'node:assert/strict';
import { KernelMessageQueue } from '../../src/runtime/os/ipc/message-queue.js';
import { IPCPermissions } from '../../src/runtime/os/ipc/types.js';

const queue = new KernelMessageQueue('uji-ipc', 10);
const payload = new Uint8Array([1, 2, 3]);
assert.deepEqual(queue.send(11, 20, 'data', payload), { success: true });
payload[0] = 99;
assert.equal(queue.getMessageCount(), 1);

assert.equal(queue.receive(21), null, 'pesan privat tidak boleh diterima PID lain');
const received = queue.receive(20);
assert.ok(received);
assert.equal(received.senderPid, 11);
assert.equal(received.targetPid, 20);
assert.deepEqual(received.payload, new Uint8Array([1, 2, 3]));
(received.payload as Uint8Array)[1] = 88;
assert.equal(queue.getMessageCount(), 0);

assert.equal(queue.send(11, 0, 'siaran', 'halo').success, true);
assert.equal(queue.receive(20)?.type, 'siaran', 'pesan broadcast dapat diterima proses');
assert.equal(queue.getMessageCount(), 0);

assert.equal(queue.send(-1, 20, 'data', 'x').success, false);
assert.equal(queue.send(11, -2, 'data', 'x').success, false);
assert.equal(queue.send(11, 20, '   ', 'x').success, false);
assert.equal(queue.send(11, 20, 'besar', new Uint8Array(KernelMessageQueue.MAX_MESSAGE_SIZE_BYTES + 1)).success, false);

const writeOnly = new KernelMessageQueue('write-only', 10, IPCPermissions.WRITE);
assert.equal(writeOnly.send(11, 20, 'data', 'izin tulis').success, true);
assert.equal(writeOnly.receive(20), null, 'hak WRITE tidak boleh memberi hak READ');
assert.equal(writeOnly.getMessageCount(), 1);

const readOnly = new KernelMessageQueue('read-only', 10, IPCPermissions.READ);
assert.equal(readOnly.send(11, 20, 'data', 'ditolak').success, false,
  'hak READ tidak boleh memberi hak WRITE');
assert.equal(readOnly.getMessageCount(), 0);

const noAccess = new KernelMessageQueue('no-access', 10, IPCPermissions.NONE);
assert.equal(noAccess.send(11, 20, 'data', 'ditolak').success, false);
assert.equal(noAccess.receive(20), null);

const deterministicIds = new KernelMessageQueue('id-test', 10);
assert.equal(deterministicIds.send(1, 2, 'a', '').success, true);
assert.equal(deterministicIds.send(1, 2, 'b', '').success, true);
const first = deterministicIds.receive(2)!;
const second = deterministicIds.receive(2)!;
assert.notEqual(first.id, second.id, 'ID pesan harus unik dalam satu antrean tanpa bergantung pada waktu/acak');

console.log('[LULUS] Uji hak akses dan isolasi payload antrean IPC selesai.');
