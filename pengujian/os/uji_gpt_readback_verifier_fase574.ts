/** Phase 574 — uji verifikasi baca-balik GPT memakai perangkat memori palsu. */
import assert from 'node:assert/strict';
import { encodeGptMetadata } from '../../src/runtime/os/storage/gpt-encoder.js';
import { planGptInstallLayout } from '../../src/runtime/os/storage/gpt-install-layout.js';
import { planGptMetadataTransaction } from '../../src/runtime/os/storage/gpt-transaction.js';
import { verifyGptMetadataReadback } from '../../src/runtime/os/storage/gpt-readback-verifier.js';
import type { BlockDevice } from '../../src/runtime/os/storage/block-device.js';

for (const sectorSize of [512, 4096] as const) {
  const capacityBytes = 16n * 1024n * 1024n;
  const layout = planGptInstallLayout({
    capacityBytes, sectorSize, alignmentBytes: BigInt(sectorSize),
    biosBootSizeBytes: BigInt(sectorSize), efiSystemSizeBytes: 128n * BigInt(sectorSize),
    minimumRootSizeBytes: 1024n * 1024n,
  });
  const metadata = encodeGptMetadata(layout, '01234567-89ab-cdef-8123-456789abcdef', [
    { index: 1, uniqueGuid: '10000000-0000-4000-8000-000000000001', name: 'BIOS Boot' },
    { index: 2, uniqueGuid: '20000000-0000-4000-8000-000000000002', name: 'NUSANTARA EFI' },
    { index: 3, uniqueGuid: '30000000-0000-4000-8000-000000000003', name: 'NUSANTARA OS' },
  ]);
  const plan = planGptMetadataTransaction(metadata, layout, capacityBytes, sectorSize);
  const memory = new Uint8Array(Number(capacityBytes));
  for (const step of plan.steps) if (step.kind === 'write') memory.set(step.data, Number(step.lba) * sectorSize);
  const device: BlockDevice = {
    capacityBytes, sectorSize, writable: false,
    async read(offset, length) { const start = Number(offset); return memory.slice(start, start + length); },
  };
  const backup = await verifyGptMetadataReadback(device, plan, 'backup');
  assert.equal(backup.verifiedRanges, 2);
  assert.equal(backup.verifiedBytes, 16384 + sectorSize);
  const primary = await verifyGptMetadataReadback(device, plan, 'primary');
  assert.equal(primary.verifiedRanges, 2);
  assert.equal(primary.verifiedBytes, 16384 + sectorSize);
  const mbr = await verifyGptMetadataReadback(device, plan, 'protective-mbr');
  assert.equal(mbr.verifiedRanges, 1);
  assert.equal(mbr.verifiedBytes, sectorSize);

  const corruptOffset = Number(layout.backupHeaderLba) * sectorSize + 20;
  const original = memory[corruptOffset];
  memory[corruptOffset] ^= 0xff;
  await assert.rejects(() => verifyGptMetadataReadback(device, plan, 'backup'), /Verifikasi backup-header gagal/u);
  memory[corruptOffset] = original;
  const wrongCapacity: BlockDevice = { ...device, capacityBytes: capacityBytes + BigInt(sectorSize) };
  await assert.rejects(() => verifyGptMetadataReadback(wrongCapacity, plan, 'backup'), /Kapasitas perangkat berubah/u);
  const wrongSector: BlockDevice = { ...device, sectorSize: sectorSize === 512 ? 4096 : 512 };
  await assert.rejects(() => verifyGptMetadataReadback(wrongSector, plan, 'backup'), /Ukuran sektor perangkat berubah/u);
}
console.log('[LULUS] Phase 574: read-back backup, primary, MBR, mismatch, capacity and sector guards (512/4096).');
