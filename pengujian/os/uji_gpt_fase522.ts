/**
 * Phase 522 — pengujian pembaca tabel partisi GPT read-only.
 */
import assert from 'node:assert/strict';
import { parseGpt } from '../../src/runtime/os/storage/gpt.js';

function crc32(bytes: Uint8Array): number {
  let crc = 0xffffffff;
  for (const byte of bytes) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit += 1) crc = (crc >>> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
  }
  return (crc ^ 0xffffffff) >>> 0;
}
function guidBytes(hex: string): Uint8Array {
  const compact = hex.replaceAll('-', '');
  const out = new Uint8Array(16);
  const groups = [compact.slice(0, 8), compact.slice(8, 12), compact.slice(12, 16)];
  const put = (value: string, offset: number) => {
    for (let i = 0; i < value.length; i += 2) out[offset + i / 2] = Number.parseInt(value.slice(i, i + 2), 16);
  };
  put(groups[0].match(/../g)!.reverse().join(''), 0);
  put(groups[1].match(/../g)!.reverse().join(''), 4);
  put(groups[2].match(/../g)!.reverse().join(''), 6);
  put(compact.slice(16), 8);
  return out;
}
function fixture(): Uint8Array {
  const sector = 512, disk = new Uint8Array(100 * sector);
  const entries = disk.subarray(2 * sector, 34 * sector);
  entries.set(guidBytes('0fc63daf-8483-4772-8e79-3d69d8477de4'), 0);
  entries.set(guidBytes('11111111-2222-3333-4444-555555555555'), 16);
  const ev = new DataView(entries.buffer, entries.byteOffset, entries.byteLength);
  ev.setBigUint64(32, 34n, true); ev.setBigUint64(40, 80n, true);
  new TextEncoder().encode('NUSANTARA').forEach((b, i) => { entries[56 + i * 2] = b; });
  const header = disk.subarray(sector, sector * 2);
  const hv = new DataView(header.buffer, header.byteOffset, header.byteLength);
  header.set(new TextEncoder().encode('EFI PART'));
  hv.setUint32(8, 0x00010000, true); hv.setUint32(12, 92, true);
  hv.setBigUint64(24, 1n, true); hv.setBigUint64(32, 99n, true);
  hv.setBigUint64(40, 34n, true); hv.setBigUint64(48, 98n, true);
  header.set(guidBytes('aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee'), 56);
  hv.setBigUint64(72, 2n, true); hv.setUint32(80, 128, true); hv.setUint32(84, 128, true);
  hv.setUint32(88, crc32(entries), true);
  const copy = header.slice(0, 92); new DataView(copy.buffer).setUint32(16, 0, true);
  hv.setUint32(16, crc32(copy), true);
  return disk;
}

function overlappingFixture(): Uint8Array {
  const disk = fixture();
  const entries = disk.subarray(2 * 512, 34 * 512);
  entries.set(guidBytes('0fc63daf-8483-4772-8e79-3d69d8477de4'), 128);
  entries.set(guidBytes('22222222-3333-4444-5555-666666666666'), 144);
  const ev = new DataView(entries.buffer, entries.byteOffset, entries.byteLength);
  ev.setBigUint64(128 + 32, 70n, true);
  ev.setBigUint64(128 + 40, 90n, true);
  const header = disk.subarray(512, 1024);
  const hv = new DataView(header.buffer, header.byteOffset, header.byteLength);
  hv.setUint32(88, crc32(entries), true);
  const copy = header.slice(0, 92);
  new DataView(copy.buffer).setUint32(16, 0, true);
  hv.setUint32(16, crc32(copy), true);
  return disk;
}

const image = fixture();
const table = parseGpt(image);
assert.throws(() => parseGpt(overlappingFixture()), /bertumpang tindih/u);
assert.equal(table.diskGuid, 'aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee');
assert.equal(table.partitions.length, 1);
assert.equal(table.partitions[0].name, 'NUSANTARA');
assert.equal(table.partitions[0].firstLba, 34n);
assert.equal(table.partitions[0].lastLba, 80n);
assert.throws(() => parseGpt(new Uint8Array(1024)), /GPT tidak valid/);
assert.throws(() => parseGpt(image, 2048), /GPT tidak valid/);
const badHeaderCrc = image.slice(); badHeaderCrc[512 + 20] ^= 0x01;
assert.throws(() => parseGpt(badHeaderCrc), /CRC header/);
const badEntriesCrc = image.slice(); badEntriesCrc[2 * 512 + 60] ^= 0x01;
assert.throws(() => parseGpt(badEntriesCrc), /CRC tabel entri/);
const badPartitionRange = image.slice();
const badEntries = badPartitionRange.subarray(2 * 512, 34 * 512);
new DataView(badEntries.buffer, badEntries.byteOffset, badEntries.byteLength)
  .setBigUint64(40, 99n, true);
const h = badPartitionRange.subarray(512, 1024);
const hv = new DataView(h.buffer, h.byteOffset, h.byteLength);
hv.setUint32(88, crc32(badEntries), true);
const hcopy = h.slice(0, 92);
new DataView(hcopy.buffer).setUint32(16, 0, true);
hv.setUint32(16, crc32(hcopy), true);
assert.throws(() => parseGpt(badPartitionRange), /rentang LBA partisi/);
console.log('[LULUS] Phase 522: parsing GPT, CRC header/entri, GUID, dan batas partisi.');
