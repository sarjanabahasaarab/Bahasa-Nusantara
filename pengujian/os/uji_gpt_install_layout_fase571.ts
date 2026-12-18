/** Phase 571 — uji perencana tata letak instalasi GPT yang murni/read-only. */
import assert from 'node:assert/strict';
import { planGptInstallLayout } from '../../src/runtime/os/storage/gpt-install-layout.js';

const mib = 1024n * 1024n;
const gib = 1024n * mib;

for (const sectorSize of [512, 4096] as const) {
  const layout = planGptInstallLayout({ capacityBytes: 32n * gib, sectorSize });
  assert.equal(layout.sectorSize, sectorSize);
  assert.equal(layout.primaryEntriesLba, 2n);
  assert.equal(layout.backupHeaderLba, layout.diskSectorCount - 1n);
  assert.ok(layout.backupEntriesLba < layout.backupHeaderLba);
  assert.equal(layout.partitions.length, 3);
  assert.deepEqual(layout.partitions.map(partition => partition.role), ['bios-boot', 'efi-system', 'root']);
  for (const partition of layout.partitions) {
    assert.ok(partition.firstLba >= layout.firstUsableLba);
    assert.ok(partition.lastLba <= layout.lastUsableLba);
    assert.equal(partition.sectorCount, partition.lastLba - partition.firstLba + 1n);
    assert.equal(partition.sizeBytes, partition.sectorCount * BigInt(sectorSize));
    assert.equal(partition.firstLba % layout.alignmentSectors, 0n);
  }
  for (let index = 1; index < layout.partitions.length; index += 1) {
    assert.ok(layout.partitions[index].firstLba > layout.partitions[index - 1].lastLba);
  }
  assert.ok(layout.partitions[2].sizeBytes >= gib);
  assert.equal(layout.partitions[0].typeGuid, '21686148-6449-6e6f-744e-656564454649');
  assert.equal(layout.partitions[1].typeGuid, 'c12a7328-f81f-11d2-ba4b-00a0c93ec93b');
  assert.equal(layout.partitions[2].typeGuid, '0fc63daf-8483-4772-8e79-3d69d8477de4');
}

const compact = planGptInstallLayout({
  capacityBytes: 4n * gib,
  sectorSize: 512,
  biosBootSizeBytes: 1n * mib,
  efiSystemSizeBytes: 128n * mib,
  minimumRootSizeBytes: 1n * gib,
});
assert.ok(compact.partitions[2].sizeBytes >= gib);
assert.throws(() => planGptInstallLayout({ capacityBytes: 0n, sectorSize: 512 }), /positif/u);
assert.throws(() => planGptInstallLayout({ capacityBytes: 1025n, sectorSize: 512 }), /kelipatan ukuran sektor/u);
assert.throws(() => planGptInstallLayout({ capacityBytes: 8n * gib, sectorSize: 2048 as unknown as 512 }), /Ukuran sektor/u);
assert.throws(() => planGptInstallLayout({ capacityBytes: 2n * gib, sectorSize: 512 }), /tidak cukup/u);
assert.throws(() => planGptInstallLayout({
  capacityBytes: 8n * gib,
  sectorSize: 512,
  alignmentBytes: 1000n,
}), /kelipatan ukuran sektor/u);
assert.throws(() => planGptInstallLayout({
  capacityBytes: 8n * gib,
  sectorSize: 512,
  efiSystemSizeBytes: 7n * gib,
}), /tidak cukup/u);

console.log('[LULUS] Phase 571: layout GPT BIOS/UEFI, alignment, metadata cadangan, kapasitas, dan batas disk.');
