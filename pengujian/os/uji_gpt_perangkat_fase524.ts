import assert from 'node:assert/strict';
import { readGptFromDevice } from '../../src/runtime/os/storage/gpt-device.js';
import type { BlockDevice } from '../../src/runtime/os/storage/block-device.js';

function crc32(bytes: Uint8Array): number {
  let crc = 0xffffffff;
  for (const byte of bytes) { crc ^= byte; for (let bit = 0; bit < 8; bit += 1) crc = (crc >>> 1) ^ ((crc & 1) ? 0xedb88320 : 0); }
  return (crc ^ 0xffffffff) >>> 0;
}
function guidBytes(hex: string): Uint8Array {
  const compact = hex.replaceAll('-', ''), out = new Uint8Array(16);
  const put = (value: string, offset: number) => { for (let i = 0; i < value.length; i += 2) out[offset + i / 2] = Number.parseInt(value.slice(i, i + 2), 16); };
  put(compact.slice(0, 8).match(/../g)!.reverse().join(''), 0);
  put(compact.slice(8, 12).match(/../g)!.reverse().join(''), 4);
  put(compact.slice(12, 16).match(/../g)!.reverse().join(''), 6);
  put(compact.slice(16), 8); return out;
}
function image(): Uint8Array {
  const disk = new Uint8Array(100 * 512), entries = disk.subarray(2 * 512, 34 * 512);
  entries.set(guidBytes('0fc63daf-8483-4772-8e79-3d69d8477de4'), 0);
  entries.set(guidBytes('11111111-2222-3333-4444-555555555555'), 16);
  const ev = new DataView(entries.buffer, entries.byteOffset, entries.byteLength);
  ev.setBigUint64(32, 34n, true); ev.setBigUint64(40, 80n, true);
  new TextEncoder().encode('NUSANTARA').forEach((b, i) => { entries[56 + i * 2] = b; });
  const h = disk.subarray(512, 1024), hv = new DataView(h.buffer, h.byteOffset, h.byteLength);
  h.set(new TextEncoder().encode('EFI PART')); hv.setUint32(8, 0x10000, true); hv.setUint32(12, 92, true);
  hv.setBigUint64(24, 1n, true); hv.setBigUint64(32, 99n, true); hv.setBigUint64(40, 34n, true); hv.setBigUint64(48, 98n, true);
  h.set(guidBytes('aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee'), 56);
  hv.setBigUint64(72, 2n, true); hv.setUint32(80, 128, true); hv.setUint32(84, 128, true); hv.setUint32(88, crc32(entries), true);
  const copy = h.slice(0, 92); new DataView(copy.buffer).setUint32(16, 0, true); hv.setUint32(16, crc32(copy), true);
  return disk;
}
class Disk implements BlockDevice {
  readonly sectorSize = 512 as const; readonly capacityBytes = 100n * 512n; readonly writable = false;
  reads: Array<{offset: bigint; length: number}> = [];
  constructor(readonly bytes: Uint8Array) {}
  async read(offset: bigint, length: number): Promise<Uint8Array> {
    this.reads.push({offset, length});
    return this.bytes.slice(Number(offset), Number(offset) + length);
  }
}

function overlappingImage(): Uint8Array {
  const disk = image();
  const entries = disk.subarray(2 * 512, 34 * 512);
  entries.set(guidBytes('0fc63daf-8483-4772-8e79-3d69d8477de4'), 128);
  entries.set(guidBytes('22222222-3333-4444-5555-666666666666'), 144);
  const ev = new DataView(entries.buffer, entries.byteOffset, entries.byteLength);
  ev.setBigUint64(160, 70n, true);
  ev.setBigUint64(168, 90n, true);
  const h = disk.subarray(512, 1024);
  const hv = new DataView(h.buffer, h.byteOffset, h.byteLength);
  hv.setUint32(88, crc32(entries), true);
  const copy = h.slice(0, 92);
  new DataView(copy.buffer).setUint32(16, 0, true);
  hv.setUint32(16, crc32(copy), true);
  return disk;
}

const bytes = image(), disk = new Disk(bytes);
const table = await readGptFromDevice(disk);
await assert.rejects(() => readGptFromDevice(new Disk(overlappingImage())), /bertumpang tindih/u);
assert.equal(table.diskGuid, 'aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee');
assert.equal(table.partitions.length, 1);
assert.equal(table.partitions[0].name, 'NUSANTARA');
assert.deepEqual(disk.reads, [{offset: 512n, length: 512}, {offset: 1024n, length: 16384}]);
assert.ok(disk.reads.reduce((sum, read) => sum + read.length, 0) < bytes.byteLength, 'harus membaca metadata saja, bukan seluruh disk');

const bad = bytes.slice(); bad[512 + 20] ^= 1;
await assert.rejects(() => readGptFromDevice(new Disk(bad)), /CRC header/u);
const badEntries = bytes.slice(); badEntries[1024 + 60] ^= 1;
await assert.rejects(() => readGptFromDevice(new Disk(badEntries)), /CRC tabel entri/u);
const shortRead: BlockDevice = {capacityBytes: 51200n, sectorSize: 512, writable: false, read: async () => new Uint8Array(1)};
await assert.rejects(() => readGptFromDevice(shortRead), /tidak lengkap/u);
console.log('[LULUS] Phase 524: GPT dibaca langsung dari perangkat blok dengan I/O metadata terbatas.');
