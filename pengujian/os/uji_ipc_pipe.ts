/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji validasi endpoint, batas baca, buffer melingkar, dan penutupan pipe.
 */
import assert from 'node:assert/strict';
import { KernelPipe } from '../../src/runtime/os/ipc/pipe.js';

const pipe = new KernelPipe('pipe-uji', 20, 10);
assert.equal(pipe.write(11, new Uint8Array([1, 2])).error?.startsWith('EPERM'), true);
assert.equal(pipe.write(10, new Uint8Array([1, 2, 3])).bytesWritten, 3);
assert.equal(pipe.getBufferedCount(), 3);
assert.deepEqual(pipe.read(21, 2), new Uint8Array(0), 'PID selain penerima tidak boleh membaca');
assert.deepEqual(pipe.read(20, 2), new Uint8Array([1, 2]));
assert.equal(pipe.getBufferedCount(), 1);
assert.deepEqual(pipe.read(20, 8), new Uint8Array([3]));

assert.deepEqual(pipe.read(-1, 1), new Uint8Array(0));
assert.deepEqual(pipe.read(20, -1), new Uint8Array(0));
assert.deepEqual(pipe.read(20, 1.5), new Uint8Array(0));
assert.deepEqual(pipe.read(20, Number.NaN), new Uint8Array(0));
assert.equal(pipe.write(-1, new Uint8Array([4])).bytesWritten, 0);
assert.equal(pipe.write(10, [4] as unknown as Uint8Array).bytesWritten, 0);

const full = new KernelPipe('pipe-penuh', 20, 10);
const oversized = new Uint8Array(KernelPipe.PIPE_BUFFER_SIZE + 10).fill(7);
assert.equal(full.write(10, oversized).bytesWritten, KernelPipe.PIPE_BUFFER_SIZE);
assert.equal(full.getBufferedCount(), KernelPipe.PIPE_BUFFER_SIZE);
assert.equal(full.write(10, new Uint8Array([8])).bytesWritten, 0);
assert.equal(full.read(20, KernelPipe.PIPE_BUFFER_SIZE).length, KernelPipe.PIPE_BUFFER_SIZE);
assert.equal(full.getBufferedCount(), 0);
// Pastikan head/tail berputar dan buffer dapat dipakai ulang.
assert.equal(full.write(10, new Uint8Array([9, 10])).bytesWritten, 2);
assert.deepEqual(full.read(20, 2), new Uint8Array([9, 10]));

const eof = new KernelPipe('pipe-eof', 20, 10);
assert.equal(eof.write(10, new Uint8Array([1])).bytesWritten, 1);
eof.closeWrite();
assert.equal(eof.isEof(), false, 'EOF belum tercapai selama masih ada data');
assert.deepEqual(eof.read(20, 1), new Uint8Array([1]));
assert.equal(eof.isEof(), true);
assert.equal(eof.write(10, new Uint8Array([2])).bytesWritten, 0);

const closedReader = new KernelPipe('pipe-closed-reader', 20, 10);
assert.equal(closedReader.write(10, new Uint8Array([1, 2])).bytesWritten, 2);
closedReader.closeRead();
assert.equal(closedReader.getBufferedCount(), 0);
assert.equal(closedReader.write(10, new Uint8Array([3])).bytesWritten, 0);
assert.deepEqual(closedReader.read(20, 2), new Uint8Array(0));

const wildcard = new KernelPipe('pipe-wildcard', 0, 0);
assert.equal(wildcard.write(99, new Uint8Array([42])).bytesWritten, 1);
assert.deepEqual(wildcard.read(77, 1), new Uint8Array([42]));

console.log('[LULUS] Uji validasi dan siklus hidup KernelPipe selesai.');
