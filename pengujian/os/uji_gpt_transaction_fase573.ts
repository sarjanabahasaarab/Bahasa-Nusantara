/** Phase 573 — uji perencana transaksi GPT tanpa I/O destruktif. */
import assert from 'node:assert/strict';
import { encodeGptMetadata } from '../../src/runtime/os/storage/gpt-encoder.js';
import { planGptMetadataTransaction } from '../../src/runtime/os/storage/gpt-transaction.js';
import { planGptInstallLayout } from '../../src/runtime/os/storage/gpt-install-layout.js';

const mib = 1024n * 1024n;
for (const sectorSize of [512, 4096] as const) {
  const capacityBytes = 16n * mib;
  const layout = planGptInstallLayout({
    capacityBytes, sectorSize, alignmentBytes: BigInt(sectorSize),
    biosBootSizeBytes: BigInt(sectorSize), efiSystemSizeBytes: 128n * BigInt(sectorSize),
    minimumRootSizeBytes: mib,
  });
  const metadata = encodeGptMetadata(layout, '01234567-89ab-cdef-8123-456789abcdef', [
    { index: 1, uniqueGuid: '10000000-0000-4000-8000-000000000001', name: 'BIOS Boot' },
    { index: 2, uniqueGuid: '20000000-0000-4000-8000-000000000002', name: 'NUSANTARA EFI' },
    { index: 3, uniqueGuid: '30000000-0000-4000-8000-000000000003', name: 'NUSANTARA OS' },
  ]);
  const plan = planGptMetadataTransaction(metadata, layout, capacityBytes, sectorSize);
  assert.deepEqual(plan.steps.map(step => step.kind === 'write' ? step.purpose : step.kind === 'flush' ? `flush:${step.after}` : `verify:${step.scope}`), [
    'backup-entries', 'backup-header', 'flush:backup', 'verify:backup',
    'primary-entries', 'primary-header', 'flush:primary', 'verify:primary',
    'protective-mbr', 'flush:protective-mbr', 'verify:protective-mbr',
  ]);
  assert.equal(plan.capacityBytes, capacityBytes);
  assert.equal(plan.steps.filter(step => step.kind === 'write').length, 5);
  const plannedBackup = plan.steps[0];
  assert.equal(plannedBackup.kind, 'write');
  if (plannedBackup.kind === 'write') {
    plannedBackup.data[0] ^= 0xff;
    assert.notEqual(plannedBackup.data[0], metadata.writes.find(item => item.purpose === 'backup-entries')!.data[0],
      'rencana harus memiliki salinan byte terpisah');
  }
  assert.throws(() => planGptMetadataTransaction(metadata, layout, capacityBytes + BigInt(sectorSize), sectorSize), /Kapasitas/u);
  assert.throws(() => planGptMetadataTransaction(metadata, layout, capacityBytes, sectorSize === 512 ? 4096 : 512), /Ukuran sektor/u);
  const badMetadata = { ...metadata, writes: metadata.writes.map(item => item.purpose === 'backup-header' ? { ...item, lba: item.lba - 1n } : item) };
  assert.throws(() => planGptMetadataTransaction(badMetadata, layout, capacityBytes, sectorSize), /backup-header/u);
}
console.log('[LULUS] Phase 573: urutan cadangan-primer-MBR, flush, verifikasi, geometri, dan isolasi buffer.');
