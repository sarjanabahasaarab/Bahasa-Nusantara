/** Phase 572 — validasi encoding metadata GPT tanpa I/O disk. */
import assert from 'node:assert/strict';
import { encodeGptMetadata } from '../../src/runtime/os/storage/gpt-encoder.js';
import { planGptInstallLayout } from '../../src/runtime/os/storage/gpt-install-layout.js';
import { parseGpt } from '../../src/runtime/os/storage/gpt.js';

const mib = 1024n * 1024n;
const diskGuid = '01234567-89ab-cdef-8123-456789abcdef';
const identities = [
  { index: 1, uniqueGuid: '10000000-0000-4000-8000-000000000001', name: 'BIOS Boot' },
  { index: 2, uniqueGuid: '20000000-0000-4000-8000-000000000002', name: 'NUSANTARA EFI' },
  { index: 3, uniqueGuid: '30000000-0000-4000-8000-000000000003', name: 'NUSANTARA OS' },
];

for (const sectorSize of [512, 4096] as const) {
  const layout = planGptInstallLayout({ capacityBytes: 8n * mib, sectorSize, alignmentBytes: BigInt(sectorSize), biosBootSizeBytes: BigInt(sectorSize), efiSystemSizeBytes: 128n * BigInt(sectorSize), minimumRootSizeBytes: 1n * mib });
  const encoded = encodeGptMetadata(layout, diskGuid, identities);
  assert.equal(encoded.writes.length, 5);
  assert.deepEqual(encoded.writes.map(item => item.purpose),
    ['protective-mbr', 'primary-entries', 'primary-header', 'backup-entries', 'backup-header']);
  for (const item of encoded.writes) {
    assert.equal(item.data.byteLength % sectorSize, 0);
  }
  const mbr = encoded.writes[0].data;
  assert.equal(mbr[510], 0x55);
  assert.equal(mbr[511], 0xaa);
  assert.equal(mbr[450], 0xee);

  // Citra sparse kecil cukup untuk menguji parser GPT primer dan CRC-nya.
  const image = new Uint8Array(Number(layout.diskSectorCount) * sectorSize);
  for (const item of encoded.writes) image.set(item.data, Number(item.lba) * sectorSize);
  const parsed = parseGpt(image, sectorSize);
  assert.equal(parsed.diskGuid, diskGuid);
  assert.equal(parsed.partitions.length, 3);
  assert.deepEqual(parsed.partitions.map(item => item.name), ['BIOS Boot', 'NUSANTARA EFI', 'NUSANTARA OS']);
  for (let i = 0; i < parsed.partitions.length; i += 1) {
    assert.equal(parsed.partitions[i].firstLba, layout.partitions[i].firstLba);
    assert.equal(parsed.partitions[i].lastLba, layout.partitions[i].lastLba);
    assert.equal(parsed.partitions[i].uniqueGuid, identities[i].uniqueGuid);
  }
}

const layout = planGptInstallLayout({ capacityBytes: 8n * mib, sectorSize: 512, alignmentBytes: 512n, biosBootSizeBytes: 512n, efiSystemSizeBytes: 128n * 512n, minimumRootSizeBytes: 1n * mib });
assert.throws(() => encodeGptMetadata(layout, '00000000-0000-0000-0000-000000000000', identities), /GUID GPT tidak valid/u);
assert.throws(() => encodeGptMetadata(layout, diskGuid, identities.slice(0, 2)), /Setiap partisi/u);
assert.throws(() => encodeGptMetadata(layout, diskGuid, [
  identities[0], { ...identities[1], uniqueGuid: identities[0].uniqueGuid }, identities[2],
]), /duplikat/u);
assert.throws(() => encodeGptMetadata(layout, diskGuid, [
  identities[0], identities[1], { ...identities[2], index: 129 },
]), /Indeks partisi/u);
assert.throws(() => encodeGptMetadata(layout, diskGuid, [
  identities[0], identities[1], { ...identities[2], name: 'X'.repeat(37) },
]), /Nama partisi/u);

console.log('[LULUS] Phase 572: metadata GPT, GUID, protective MBR, CRC header/tabel, parser round-trip 512/4096.');
