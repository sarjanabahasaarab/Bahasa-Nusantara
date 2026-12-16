/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Regresi validasi dan isolasi pemetaan shared memory.
 */
import assert from 'node:assert/strict';
import { SharedMemoryManager } from '../../src/runtime/os/ipc/shared-memory.js';
import { AddressSpace } from '../../src/runtime/os/memory/address-space.js';
import { PagePermissions } from '../../src/runtime/os/memory/types.js';
import { UserRegionType } from '../../src/runtime/os/memory/address-space.js';

const manager = new SharedMemoryManager();
assert.equal(manager.createRegion('buffer-uji', 10, 5000), true);
assert.equal(manager.createRegion('buffer-uji', 10, 4096), false, 'ID region duplikat ditolak');
assert.equal(manager.createRegion('', 10, 4096), false);
assert.equal(manager.createRegion('../buffer', 10, 4096), false);
assert.equal(manager.createRegion('buffer-nan', 10, Number.NaN), false);
assert.equal(manager.createRegion('buffer-infinite', 10, Number.POSITIVE_INFINITY), false);
assert.equal(manager.createRegion('buffer-zero', 10, 0), false);
assert.equal(manager.createRegion('buffer-pid', -1, 4096), false);
assert.equal(manager.createRegion('buffer-fraction', 1.5, 4096), false);
assert.equal(manager.createRegion('buffer-too-large', 10, 64 * 1024 * 1024 + 1), false,
  'ukuran di atas batas alokasi simulasi ditolak');

const unauthorizedSpace = new AddressSpace();
assert.equal(manager.attach('buffer-uji', 11, unauthorizedSpace, 0x400000n), false,
  'proses yang belum diberi izin tidak boleh memasang region');
assert.equal(unauthorizedSpace.translate(0x400000n), null);

assert.equal(manager.grantAccess('buffer-uji', 99, 11), false, 'hanya pemilik yang dapat memberi izin');
assert.equal(manager.grantAccess('buffer-uji', 10, -1), false, 'PID tujuan tidak valid ditolak');
assert.equal(manager.grantAccess('buffer-uji', 10, 11), true);

const targetSpace = new AddressSpace();
assert.equal(manager.attach('buffer-uji', 11, targetSpace, 0x400001n), false, 'alamat tidak selaras halaman ditolak');
assert.equal(manager.attach('buffer-uji', 11, targetSpace, 0x400000n, 0x10 as PagePermissions), false,
  'bit izin yang tidak dikenal ditolak');
assert.equal(manager.attach('buffer-uji', 11, targetSpace, 0x400000n, PagePermissions.EXECUTE), false,
  'pemetaan tanpa izin baca ditolak');
assert.equal(manager.attach('buffer-uji', 11, targetSpace, 0xFFFF_8000_0000_0000n), false,
  'alamat ruang kernel ditolak');
assert.equal(manager.attach('buffer-uji', 11, targetSpace, 0x0000_7FFF_FFFF_F000n), false,
  'rentang yang melewati batas ruang pengguna ditolak');

assert.equal(manager.attach('buffer-uji', 11, targetSpace, 0x400000n), true);
assert.equal(targetSpace.translate(0x400000n), 0x0050_0000n);
assert.equal(targetSpace.translate(0x401000n), 0x0050_1000n);
assert.equal(targetSpace.getRegion('shm_buffer-uji')?.sizeBytes, 5000);
assert.equal(targetSpace.getRegion('shm_buffer-uji')?.isShared, true);
assert.equal(targetSpace.getPermissions(0x400000n), PagePermissions.USER_READ_WRITE);
assert.equal(manager.attach('buffer-uji', 11, targetSpace, 0x400000n), false,
  'attach kedua tidak boleh menimpa region yang sudah dipasang');

const collisionSpace = new AddressSpace();
collisionSpace.mapPage(0x601000n, 0x0090_0000n, PagePermissions.USER_READ_WRITE, true);
assert.equal(manager.attach('buffer-uji', 11, collisionSpace, 0x600000n), false,
  'collision pada halaman kedua membatalkan seluruh attach');
assert.equal(collisionSpace.translate(0x600000n), null,
  'halaman pertama tidak boleh tertinggal setelah preflight collision gagal');
assert.equal(collisionSpace.translate(0x601000n), 0x0090_0000n,
  'pemetaan milik proses tidak boleh berubah');

const regionCollisionSpace = new AddressSpace();
regionCollisionSpace.addRegion({
  id: 'existing',
  type: UserRegionType.DATA,
  virtualAddress: 0x700000n,
  sizeBytes: 4096,
  permissions: PagePermissions.USER_READ_WRITE,
  isShared: false,
  name: 'existing',
});
assert.equal(manager.attach('buffer-uji', 11, regionCollisionSpace, 0x700000n), false,
  'rentang region yang bertumpuk ditolak');
assert.equal(regionCollisionSpace.translate(0x700000n), null);

const badPidSpace = new AddressSpace();
assert.equal(manager.attach('buffer-uji', Number.NaN, badPidSpace, 0x800000n), false);
assert.equal(manager.attach('buffer-uji', 11, badPidSpace, 0x800000n, Number.NaN as PagePermissions), false);
assert.equal(manager.attach('buffer-uji', 11, badPidSpace, 0x800000n, Number.MAX_SAFE_INTEGER as PagePermissions), false);

// Rentang frame simulasi harus unik meskipun region sebelumnya lebih dari 16 halaman.
assert.equal(manager.createRegion('region-besar', 10, 20 * 4096), true);
assert.equal(manager.createRegion('region-setelah-besar', 10, 4096), true);
const largeRegionSpace = new AddressSpace();
const nextRegionSpace = new AddressSpace();
assert.equal(manager.attach('region-besar', 10, largeRegionSpace, 0x900000n), true);
assert.equal(manager.attach('region-setelah-besar', 10, nextRegionSpace, 0xA00000n), true);
assert.equal(largeRegionSpace.translate(0x900000n), 0x0050_2000n);
assert.equal(largeRegionSpace.translate(0x913000n), 0x0051_5000n);
assert.equal(nextRegionSpace.translate(0xA00000n), 0x0051_6000n,
  'frame region berikutnya tidak boleh bertabrakan dengan region besar sebelumnya');

console.log('[LULUS] Uji validasi dan isolasi shared memory selesai.');
