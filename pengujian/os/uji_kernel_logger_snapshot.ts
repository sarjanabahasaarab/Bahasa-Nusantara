/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Pengujian isolasi snapshot riwayat KernelLogger.
 */
import assert from 'node:assert/strict';
import { KernelLogger } from '../../src/runtime/os/kernel/kernel-logger.js';
import { LogLevel } from '../../src/runtime/os/kernel/types.js';

const logger = new KernelLogger(LogLevel.DEBUG);
logger.info('BOOT', 'Kernel siap', 12);

const snapshot = logger.getEntries();
assert.equal(snapshot.length, 1);
assert.equal(snapshot[0].message, 'Kernel siap');

// Mutasi objek entri hasil baca tidak boleh mengubah data internal.
(snapshot[0] as { message: string }).message = 'riwayat dimanipulasi';
// Mutasi struktur array hasil baca juga tidak boleh menghapus entri internal.
(snapshot as unknown as Array<{ message: string; timestampTicks: number; level: LogLevel; subsystem: string }>).pop();

const afterMutation = logger.getEntries();
assert.equal(afterMutation.length, 1);
assert.equal(afterMutation[0].message, 'Kernel siap');
assert.equal(afterMutation[0].timestampTicks, 12);

// Setiap pembacaan harus memberikan snapshot terpisah.
assert.notEqual(afterMutation, logger.getEntries());
assert.notEqual(afterMutation[0], logger.getEntries()[0]);

console.log('[LULUS] KernelLogger melindungi riwayat internal dari mutasi snapshot');
