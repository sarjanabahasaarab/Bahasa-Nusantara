import assert from 'node:assert/strict';
import { readGptFromDevice } from '../../src/runtime/os/storage/gpt-device.js';
import type { BlockDevice } from '../../src/runtime/os/storage/block-device.js';

const SECTOR_SIZE = 512;
const DISK_SECTORS = 100;
const ENTRY_COUNT = 128;
const ENTRY_SIZE = 128;
const ENTRY_BYTES = ENTRY_COUNT * ENTRY_SIZE;
const PRIMARY_ENTRIES_LBA = 2;
const BACKUP_ENTRIES_LBA = 67;

function crc32(bytes: Uint8Array): number {
  let crc = 0xffffffff;
  for (const byte of bytes) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit += 1) {
      crc = (crc >>> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
    }
  }
  return (crc ^ 0xffffffff) >>> 0;
}

function guidBytes(hex: string): Uint8Array {
  const compact = hex.replaceAll('-', '');
  const out = new Uint8Array(16);
  const put = (value: string, offset: number) => {
    for (let i = 0; i < value.length; i += 2) {
      out[offset + i / 2] = Number.parseInt(value.slice(i, i + 2), 16);
    }
  };
  put(compact.slice(0, 8).match(/../g)!.reverse().join(''), 0);
  put(compact.slice(8, 12).match(/../g)!.reverse().join(''), 4);
  put(compact.slice(12, 16).match(/../g)!.reverse().join(''), 6);
  put(compact.slice(16), 8);
  return out;
}

function updateHeaderCrc(header: Uint8Array): void {
  const view = new DataView(header.buffer, header.byteOffset, header.byteLength);
  view.setUint32(16, 0, true);
  view.setUint32(16, crc32(header.subarray(0, 92)), true);
}

function updateHeader(disk: Uint8Array, headerLba: number, entriesLba: number): void {
  const entries = disk.subarray(entriesLba * SECTOR_SIZE, entriesLba * SECTOR_SIZE + ENTRY_BYTES);
  const header = disk.subarray(headerLba * SECTOR_SIZE, (headerLba + 1) * SECTOR_SIZE);
  const view = new DataView(header.buffer, header.byteOffset, header.byteLength);
  view.setUint32(88, crc32(entries), true);
  updateHeaderCrc(header);
}

function makeHeader(disk: Uint8Array, currentLba: number, backupLba: number, entriesLba: number): void {
  const header = disk.subarray(currentLba * SECTOR_SIZE, (currentLba + 1) * SECTOR_SIZE);
  const view = new DataView(header.buffer, header.byteOffset, header.byteLength);
  header.set(new TextEncoder().encode('EFI PART'));
  view.setUint32(8, 0x10000, true);
  view.setUint32(12, 92, true);
  view.setBigUint64(24, BigInt(currentLba), true);
  view.setBigUint64(32, BigInt(backupLba), true);
  view.setBigUint64(40, 34n, true);
  view.setBigUint64(48, 66n, true);
  header.set(guidBytes('aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee'), 56);
  view.setBigUint64(72, BigInt(entriesLba), true);
  view.setUint32(80, ENTRY_COUNT, true);
  view.setUint32(84, ENTRY_SIZE, true);
  const entries = disk.subarray(entriesLba * SECTOR_SIZE, entriesLba * SECTOR_SIZE + ENTRY_BYTES);
  view.setUint32(88, crc32(entries), true);
  updateHeaderCrc(header);
}

function makeEntry(entries: Uint8Array, offset: number, first: bigint, last: bigint,
                   id: string): void {
  entries.set(guidBytes('0fc63daf-8483-4772-8e79-3d69d8477de4'), offset);
  entries.set(guidBytes(id), offset + 16);
  const view = new DataView(entries.buffer, entries.byteOffset + offset, ENTRY_SIZE);
  view.setBigUint64(32, first, true);
  view.setBigUint64(40, last, true);
  new TextEncoder().encode('NUSANTARA').forEach((byte, index) => {
    entries[offset + 56 + index * 2] = byte;
  });
}

function makeProtectiveMbr(disk: Uint8Array): void {
  const mbr = disk.subarray(0, SECTOR_SIZE);
  const view = new DataView(mbr.buffer, mbr.byteOffset, mbr.byteLength);
  mbr[446] = 0x00;
  mbr[447] = 0x00; mbr[448] = 0x02; mbr[449] = 0x00;
  mbr[450] = 0xee;
  mbr[451] = 0xff; mbr[452] = 0xff; mbr[453] = 0xff;
  view.setUint32(454, 1, true);
  view.setUint32(458, DISK_SECTORS - 1, true);
  mbr[510] = 0x55;
  mbr[511] = 0xaa;
}

function image(): Uint8Array {
  const disk = new Uint8Array(DISK_SECTORS * SECTOR_SIZE);
  makeProtectiveMbr(disk);
  const primaryEntries = disk.subarray(
    PRIMARY_ENTRIES_LBA * SECTOR_SIZE,
    PRIMARY_ENTRIES_LBA * SECTOR_SIZE + ENTRY_BYTES,
  );
  makeEntry(primaryEntries, 0, 34n, 60n, '11111111-2222-3333-4444-555555555555');
  const backupEntries = disk.subarray(
    BACKUP_ENTRIES_LBA * SECTOR_SIZE,
    BACKUP_ENTRIES_LBA * SECTOR_SIZE + ENTRY_BYTES,
  );
  backupEntries.set(primaryEntries);
  makeHeader(disk, 1, DISK_SECTORS - 1, PRIMARY_ENTRIES_LBA);
  makeHeader(disk, DISK_SECTORS - 1, 1, BACKUP_ENTRIES_LBA);
  return disk;
}

class Disk implements BlockDevice {
  readonly sectorSize = 512 as const;
  readonly capacityBytes = BigInt(DISK_SECTORS * SECTOR_SIZE);
  readonly writable = false;
  reads: Array<{ offset: bigint; length: number }> = [];
  constructor(readonly bytes: Uint8Array) {}
  async read(offset: bigint, length: number): Promise<Uint8Array> {
    this.reads.push({ offset, length });
    return this.bytes.slice(Number(offset), Number(offset) + length);
  }
}

function overlappingImage(): Uint8Array {
  const disk = image();
  const primaryEntries = disk.subarray(
    PRIMARY_ENTRIES_LBA * SECTOR_SIZE,
    PRIMARY_ENTRIES_LBA * SECTOR_SIZE + ENTRY_BYTES,
  );
  makeEntry(primaryEntries, ENTRY_SIZE, 50n, 65n,
    '22222222-3333-4444-5555-666666666666');
  disk.subarray(BACKUP_ENTRIES_LBA * SECTOR_SIZE,
    BACKUP_ENTRIES_LBA * SECTOR_SIZE + ENTRY_BYTES).set(primaryEntries);
  updateHeader(disk, 1, PRIMARY_ENTRIES_LBA);
  updateHeader(disk, DISK_SECTORS - 1, BACKUP_ENTRIES_LBA);
  return disk;
}

const bytes = image();
const disk = new Disk(bytes);
const table = await readGptFromDevice(disk);
assert.equal(table.diskGuid, 'aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee');
assert.equal(table.partitions.length, 1);
assert.equal(table.partitions[0].name, 'NUSANTARA');
assert.deepEqual(disk.reads, [
  { offset: 0n, length: 512 },
  { offset: 512n, length: 512 },
  { offset: 99n * 512n, length: 512 },
  { offset: 2n * 512n, length: ENTRY_BYTES },
  { offset: 67n * 512n, length: ENTRY_BYTES },
]);
assert.ok(disk.reads.reduce((sum, read) => sum + read.length, 0) < bytes.byteLength,
  'harus membaca metadata dua salinan saja, bukan seluruh disk');

await assert.rejects(() => readGptFromDevice(new Disk(overlappingImage())),
  /bertumpang tindih/u);

const badMbrSignature = bytes.slice();
badMbrSignature[510] = 0;
await assert.rejects(() => readGptFromDevice(new Disk(badMbrSignature)),
  /signature protective MBR/u);

const missingProtectiveEntry = bytes.slice();
missingProtectiveEntry[450] = 0;
await assert.rejects(() => readGptFromDevice(new Disk(missingProtectiveEntry)),
  /entri protective MBR/u);

const shortProtectiveRange = bytes.slice();
new DataView(shortProtectiveRange.buffer).setUint32(458, DISK_SECTORS - 2, true);
await assert.rejects(() => readGptFromDevice(new Disk(shortProtectiveRange)),
  /ukuran protective MBR/u);

const hybridMbr = bytes.slice();
hybridMbr[462 + 4] = 0x83;
await assert.rejects(() => readGptFromDevice(new Disk(hybridMbr)),
  /hybrid MBR tidak didukung/u);

const badPrimaryHeader = bytes.slice();
badPrimaryHeader[512 + 24] ^= 1;
await assert.rejects(() => readGptFromDevice(new Disk(badPrimaryHeader)),
  /CRC header salinan utama/u);

const badBackupHeader = bytes.slice();
badBackupHeader[99 * SECTOR_SIZE + 24] ^= 1;
await assert.rejects(() => readGptFromDevice(new Disk(badBackupHeader)),
  /CRC header salinan cadangan/u);

const badPrimaryEntries = bytes.slice();
badPrimaryEntries[PRIMARY_ENTRIES_LBA * SECTOR_SIZE + 60] ^= 1;
await assert.rejects(() => readGptFromDevice(new Disk(badPrimaryEntries)),
  /CRC tabel entri utama/u);

const badBackupEntries = bytes.slice();
badBackupEntries[BACKUP_ENTRIES_LBA * SECTOR_SIZE + 60] ^= 1;
await assert.rejects(() => readGptFromDevice(new Disk(badBackupEntries)),
  /CRC tabel entri cadangan/u);

const mismatchedHeaders = bytes.slice();
mismatchedHeaders[99 * SECTOR_SIZE + 56] ^= 1;
updateHeaderCrc(mismatchedHeaders.subarray(99 * SECTOR_SIZE, 100 * SECTOR_SIZE));
await assert.rejects(() => readGptFromDevice(new Disk(mismatchedHeaders)),
  /header utama dan cadangan tidak konsisten/u);

const mismatchedBackupArray = bytes.slice();
mismatchedBackupArray[BACKUP_ENTRIES_LBA * SECTOR_SIZE + 60] ^= 1;
updateHeader(mismatchedBackupArray, DISK_SECTORS - 1, BACKUP_ENTRIES_LBA);
await assert.rejects(() => readGptFromDevice(new Disk(mismatchedBackupArray)),
  /header utama dan cadangan tidak konsisten/u);

const shortRead: BlockDevice = {
  capacityBytes: 51200n,
  sectorSize: 512,
  writable: false,
  read: async () => new Uint8Array(1),
};
await assert.rejects(() => readGptFromDevice(shortRead), /tidak lengkap/u);

console.log('[LULUS] Phase 524: GPT utama dan cadangan dibaca, diverifikasi CRC, geometri, dan konsistensinya.');
