/**
 * Phase 524 — membaca metadata GPT langsung dari perangkat blok.
 * Membaca dan membandingkan kedua salinan GPT; operasi read-only.
 */
import { readBlocks, type BlockDevice } from './block-device.js';
import type { GptPartition, GptTable } from './gpt.js';

const ZERO_GUID = '00000000-0000-0000-0000-000000000000';
const MAX_GPT_ENTRIES = 16384;
const MAX_GPT_ENTRY_BYTES = 16 * 1024 * 1024;

interface ParsedHeader {
  readonly currentLba: bigint;
  readonly backupLba: bigint;
  readonly firstUsableLba: bigint;
  readonly lastUsableLba: bigint;
  readonly diskGuid: string;
  readonly entriesLba: bigint;
  readonly entryCount: number;
  readonly entrySize: number;
  readonly entriesCrc: number;
  readonly entriesBytes: number;
  readonly entriesSectors: number;
}

function fail(message: string): never {
  throw new Error(`GPT perangkat tidak valid: ${message}`);
}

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

function guid(bytes: Uint8Array, offset: number): string {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const a = view.getUint32(offset, true).toString(16).padStart(8, '0');
  const b = view.getUint16(offset + 4, true).toString(16).padStart(4, '0');
  const c = view.getUint16(offset + 6, true).toString(16).padStart(4, '0');
  const tail = Array.from(bytes.subarray(offset + 8, offset + 16),
    value => value.toString(16).padStart(2, '0')).join('');
  return `${a}-${b}-${c}-${tail.slice(0, 4)}-${tail.slice(4)}`;
}

function validateProtectiveMbr(sector: Uint8Array, sectorCount: bigint): void {
  if (sector.byteLength < 512 || sector[510] !== 0x55 || sector[511] !== 0xaa) {
    fail('signature protective MBR tidak valid');
  }
  const view = new DataView(sector.buffer, sector.byteOffset, sector.byteLength);
  const entryOffset = 446;
  if (sector[entryOffset] !== 0x00 || sector[entryOffset + 4] !== 0xee ||
      view.getUint32(entryOffset + 8, true) !== 1) {
    fail('entri protective MBR utama tidak valid');
  }
  const expectedSectors = Number(
    sectorCount - 1n > 0xffffffffn ? 0xffffffffn : sectorCount - 1n,
  );
  if (view.getUint32(entryOffset + 12, true) !== expectedSectors) {
    fail('ukuran protective MBR tidak mencakup rentang disk yang benar');
  }
  for (let index = 1; index < 4; index += 1) {
    const offset = entryOffset + index * 16;
    for (let byte = 0; byte < 16; byte += 1) {
      if (sector[offset + byte] !== 0) {
        fail('hybrid MBR tidak didukung; entri selain protective MBR harus kosong');
      }
    }
  }
}

function parseHeader(
  sector: Uint8Array,
  expectedLba: bigint,
  expectedBackupLba: bigint,
  sectorCount: bigint,
  sectorSize: number,
  copy: 'utama' | 'cadangan',
): ParsedHeader {
  const header = new DataView(sector.buffer, sector.byteOffset, sector.byteLength);
  if (new TextDecoder('ascii').decode(sector.subarray(0, 8)) !== 'EFI PART') {
    fail(`signature EFI PART salinan ${copy} tidak ditemukan`);
  }
  const revision = header.getUint32(8, true);
  const headerSize = header.getUint32(12, true);
  const storedHeaderCrc = header.getUint32(16, true);
  if (revision !== 0x00010000 || headerSize < 92 || headerSize > sectorSize) {
    fail(`revisi atau ukuran header salinan ${copy} tidak didukung`);
  }
  if (header.getUint32(20, true) !== 0) {
    fail(`reserved header salinan ${copy} tidak nol`);
  }

  const headerForCrc = sector.slice(0, headerSize);
  new DataView(headerForCrc.buffer, headerForCrc.byteOffset, headerForCrc.byteLength)
    .setUint32(16, 0, true);
  if (crc32(headerForCrc) !== storedHeaderCrc) {
    fail(`CRC header salinan ${copy} tidak cocok`);
  }

  const currentLba = header.getBigUint64(24, true);
  const backupLba = header.getBigUint64(32, true);
  const firstUsableLba = header.getBigUint64(40, true);
  const lastUsableLba = header.getBigUint64(48, true);
  const diskGuid = guid(sector, 56);
  const entriesLba = header.getBigUint64(72, true);
  const entryCount = header.getUint32(80, true);
  const entrySize = header.getUint32(84, true);
  const entriesCrc = header.getUint32(88, true);

  if (currentLba !== expectedLba || backupLba !== expectedBackupLba) {
    fail(`relasi LBA header salinan ${copy} tidak sesuai posisi standar`);
  }
  if (firstUsableLba < 2n || firstUsableLba > lastUsableLba ||
      lastUsableLba >= sectorCount - 1n) {
    fail(`rentang LBA usable salinan ${copy} tidak valid`);
  }
  if (diskGuid === ZERO_GUID) fail(`GUID disk salinan ${copy} kosong`);
  if (entryCount < 1 || entryCount > MAX_GPT_ENTRIES ||
      entrySize < 128 || entrySize > 4096 || entrySize % 8 !== 0) {
    fail(`ukuran/jumlah entri salinan ${copy} tidak didukung`);
  }

  const entriesBytes = entryCount * entrySize;
  if (!Number.isSafeInteger(entriesBytes) || entriesBytes > MAX_GPT_ENTRY_BYTES) {
    fail(`tabel entri salinan ${copy} melampaui batas 16 MiB`);
  }
  const entriesSectors = Math.ceil(entriesBytes / sectorSize);
  const entriesEndLba = entriesLba + BigInt(entriesSectors);
  if (entriesLba < 2n || entriesEndLba > sectorCount ||
      entriesEndLba <= entriesLba) {
    fail(`tabel entri salinan ${copy} berada di luar rentang disk`);
  }

  if (copy === 'utama') {
    if (entriesEndLba > firstUsableLba || entriesEndLba > expectedBackupLba) {
      fail('tabel entri utama bertumpang tindih dengan area usable atau header cadangan');
    }
  } else if (entriesLba <= lastUsableLba || entriesEndLba > expectedLba) {
    fail('tabel entri cadangan bertumpang tindih dengan area usable atau header cadangan');
  }

  return {
    currentLba, backupLba, firstUsableLba, lastUsableLba, diskGuid,
    entriesLba, entryCount, entrySize, entriesCrc, entriesBytes, entriesSectors,
  };
}

function assertHeadersMatch(primary: ParsedHeader, backup: ParsedHeader): void {
  if (primary.backupLba !== backup.currentLba ||
      backup.backupLba !== primary.currentLba ||
      primary.firstUsableLba !== backup.firstUsableLba ||
      primary.lastUsableLba !== backup.lastUsableLba ||
      primary.diskGuid !== backup.diskGuid ||
      primary.entryCount !== backup.entryCount ||
      primary.entrySize !== backup.entrySize ||
      primary.entriesCrc !== backup.entriesCrc ||
      primary.entriesBytes !== backup.entriesBytes) {
    fail('header utama dan cadangan tidak konsisten');
  }
}

function assertEntriesMatch(primary: Uint8Array, backup: Uint8Array): void {
  if (primary.byteLength !== backup.byteLength) fail('ukuran tabel utama dan cadangan berbeda');
  for (let index = 0; index < primary.byteLength; index += 1) {
    if (primary[index] !== backup[index]) {
      fail(`isi tabel utama dan cadangan berbeda pada byte ${index}`);
    }
  }
}

/** Membaca kedua salinan GPT dengan I/O metadata terbatas dan hanya-baca. */
export async function readGptFromDevice(device: BlockDevice): Promise<GptTable> {
  if (!device || (device.sectorSize !== 512 && device.sectorSize !== 4096)) {
    fail('perangkat atau ukuran sektor tidak didukung');
  }
  if (device.capacityBytes <= BigInt(device.sectorSize * 2) ||
      device.capacityBytes % BigInt(device.sectorSize) !== 0n) {
    fail('kapasitas perangkat tidak valid');
  }

  const sectorSize = device.sectorSize;
  const sectorCount = device.capacityBytes / BigInt(sectorSize);
  if (sectorCount < 6n) fail('perangkat terlalu kecil untuk GPT utama dan cadangan');

  const protectiveMbr = await readBlocks(device, 0n, 1);
  validateProtectiveMbr(protectiveMbr, sectorCount);
  const primarySector = await readBlocks(device, 1n, 1);
  const backupHeaderLba = sectorCount - 1n;
  const backupSector = await readBlocks(device, backupHeaderLba, 1);
  const primary = parseHeader(primarySector, 1n, backupHeaderLba,
    sectorCount, sectorSize, 'utama');
  const backup = parseHeader(backupSector, backupHeaderLba, 1n,
    sectorCount, sectorSize, 'cadangan');
  assertHeadersMatch(primary, backup);

  const primaryBuffer = await readBlocks(device, primary.entriesLba, primary.entriesSectors);
  const backupBuffer = await readBlocks(device, backup.entriesLba, backup.entriesSectors);
  const primaryEntries = primaryBuffer.subarray(0, primary.entriesBytes);
  const backupEntries = backupBuffer.subarray(0, backup.entriesBytes);
  if (crc32(primaryEntries) !== primary.entriesCrc) fail('CRC tabel entri utama tidak cocok');
  if (crc32(backupEntries) !== backup.entriesCrc) fail('CRC tabel entri cadangan tidak cocok');
  assertEntriesMatch(primaryEntries, backupEntries);

  const partitions: GptPartition[] = [];
  const partitionRanges: Array<{ firstLba: bigint; lastLba: bigint; index: number }> = [];
  const seenGuids = new Set<string>();
  for (let index = 0; index < primary.entryCount; index += 1) {
    const offset = index * primary.entrySize;
    const typeGuid = guid(primaryEntries, offset);
    if (typeGuid === ZERO_GUID) continue;
    const uniqueGuid = guid(primaryEntries, offset + 16);
    const view = new DataView(primaryEntries.buffer,
      primaryEntries.byteOffset + offset, primary.entrySize);
    const firstLba = view.getBigUint64(32, true);
    const lastLba = view.getBigUint64(40, true);
    const attributes = view.getBigUint64(48, true);
    if (uniqueGuid === ZERO_GUID || seenGuids.has(uniqueGuid)) {
      fail(`GUID partisi kosong/duplikat pada entri ${index + 1}`);
    }
    if (firstLba < primary.firstUsableLba ||
        lastLba > primary.lastUsableLba || lastLba < firstLba) {
      fail(`rentang LBA partisi ${index + 1} tidak valid`);
    }
    seenGuids.add(uniqueGuid);
    partitionRanges.push({ firstLba, lastLba, index: index + 1 });
    const nameBytes = primaryEntries.subarray(offset + 56,
      offset + Math.min(primary.entrySize, 128));
    const name = new TextDecoder('utf-16le').decode(nameBytes).replace(/\u0000+$/u, '');
    partitions.push({
      index: index + 1, typeGuid, uniqueGuid, firstLba, lastLba, attributes, name,
    });
  }

  partitionRanges.sort((a, b) =>
    a.firstLba < b.firstLba ? -1 : a.firstLba > b.firstLba ? 1 : 0);
  for (let index = 1; index < partitionRanges.length; index += 1) {
    const previous = partitionRanges[index - 1];
    const current = partitionRanges[index];
    if (current.firstLba <= previous.lastLba) {
      fail(`partisi ${current.index} bertumpang tindih dengan partisi ${previous.index}`);
    }
  }

  return {
    diskGuid: primary.diskGuid,
    currentLba: primary.currentLba,
    backupLba: primary.backupLba,
    firstUsableLba: primary.firstUsableLba,
    lastUsableLba: primary.lastUsableLba,
    sectorSize,
    partitions,
  };
}
