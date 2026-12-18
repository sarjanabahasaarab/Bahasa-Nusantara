/**
 * Phase 572 — penyusun metadata GPT menjadi sektor byte.
 * Tidak melakukan I/O. Hasilnya harus ditulis oleh lapisan installer terpisah.
 */
import type { GptInstallLayout } from './gpt-install-layout.js';

export interface GptEncodedPartition {
  readonly index: number;
  readonly uniqueGuid: string;
  readonly name: string;
  readonly attributes?: bigint;
}
export interface GptMetadataWrite {
  readonly lba: bigint;
  readonly data: Uint8Array;
  readonly purpose: 'protective-mbr' | 'primary-entries' | 'primary-header' | 'backup-entries' | 'backup-header';
}
export interface GptMetadataImage {
  readonly sectorSize: number;
  readonly diskGuid: string;
  readonly writes: readonly GptMetadataWrite[];
}

const ENTRY_COUNT = 128;
const ENTRY_SIZE = 128;
const HEADER_SIZE = 92;
const ZERO_GUID = '00000000-0000-0000-0000-000000000000';

function crc32(bytes: Uint8Array): number {
  let crc = 0xffffffff;
  for (const byte of bytes) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit += 1) crc = (crc >>> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
  }
  return (crc ^ 0xffffffff) >>> 0;
}

function parseGuid(value: string): Uint8Array {
  const normalized = value.toLowerCase();
  if (!/^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/u.test(normalized) || normalized === ZERO_GUID) {
    throw new RangeError(`GUID GPT tidak valid: ${value}`);
  }
  const hex = normalized.replace(/-/gu, '');
  const bytes = Uint8Array.from(hex.match(/.{2}/gu)!, part => Number.parseInt(part, 16));
  return Uint8Array.of(
    bytes[3], bytes[2], bytes[1], bytes[0],
    bytes[5], bytes[4], bytes[7], bytes[6],
    ...bytes.subarray(8),
  );
}

function writeGuid(target: Uint8Array, offset: number, value: string): void {
  target.set(parseGuid(value), offset);
}

function buildHeader(
  sectorSize: number,
  currentLba: bigint,
  backupLba: bigint,
  entriesLba: bigint,
  firstUsableLba: bigint,
  lastUsableLba: bigint,
  diskGuid: string,
  entriesCrc: number,
): Uint8Array {
  const sector = new Uint8Array(sectorSize);
  const view = new DataView(sector.buffer);
  sector.set(new TextEncoder().encode('EFI PART'), 0);
  view.setUint32(8, 0x00010000, true);
  view.setUint32(12, HEADER_SIZE, true);
  view.setBigUint64(24, currentLba, true);
  view.setBigUint64(32, backupLba, true);
  view.setBigUint64(40, firstUsableLba, true);
  view.setBigUint64(48, lastUsableLba, true);
  writeGuid(sector, 56, diskGuid);
  view.setBigUint64(72, entriesLba, true);
  view.setUint32(80, ENTRY_COUNT, true);
  view.setUint32(84, ENTRY_SIZE, true);
  view.setUint32(88, entriesCrc, true);
  view.setUint32(16, crc32(sector.subarray(0, HEADER_SIZE)), true);
  return sector;
}

function buildEntries(
  sectorSize: number,
  partitions: readonly GptEncodedPartition[],
  layout: GptInstallLayout,
): Uint8Array {
  const table = new Uint8Array(ENTRY_COUNT * ENTRY_SIZE);
  const seen = new Set<string>();
  for (const partition of partitions) {
    if (!Number.isInteger(partition.index) || partition.index < 1 || partition.index > ENTRY_COUNT) {
      throw new RangeError('Indeks partisi harus 1 sampai 128');
    }
    if (seen.has(partition.uniqueGuid.toLowerCase())) throw new RangeError('GUID unik partisi duplikat');
    seen.add(partition.uniqueGuid.toLowerCase());
    const planned = layout.partitions.find(item => item.index === partition.index);
    if (!planned) throw new RangeError(`Partisi ${partition.index} tidak ada dalam rencana`);
    const offset = (partition.index - 1) * ENTRY_SIZE;
    writeGuid(table, offset, planned.typeGuid);
    writeGuid(table, offset + 16, partition.uniqueGuid);
    const view = new DataView(table.buffer, table.byteOffset + offset, ENTRY_SIZE);
    view.setBigUint64(32, planned.firstLba, true);
    view.setBigUint64(40, planned.lastLba, true);
    const attributes = partition.attributes ?? 0n;
    if (attributes < 0n || attributes > 0xffffffffffffffffn) throw new RangeError('Atribut partisi di luar rentang uint64');
    view.setBigUint64(48, attributes, true);
    const name = new TextEncoder().encode(partition.name);
    if (name.length > 72) throw new RangeError('Nama partisi terlalu panjang');
    const utf16 = new Uint8Array(72);
    for (let i = 0; i < partition.name.length; i += 1) {
      const code = partition.name.charCodeAt(i);
      if (code >= 0xd800 && code <= 0xdfff) throw new RangeError('Nama partisi tidak boleh berisi surrogate UTF-16 terpisah');
      new DataView(utf16.buffer).setUint16(i * 2, code, true);
    }
    table.set(utf16, offset + 56);
  }
  const paddedLength = Math.ceil(table.byteLength / sectorSize) * sectorSize;
  if (paddedLength === table.byteLength) return table;
  const padded = new Uint8Array(paddedLength);
  padded.set(table);
  return padded;
}

function buildProtectiveMbr(sectorSize: number, diskSectorCount: bigint): Uint8Array {
  const mbr = new Uint8Array(sectorSize);
  const view = new DataView(mbr.buffer);
  mbr[446 + 1] = 0x00; mbr[446 + 2] = 0x02; mbr[446 + 3] = 0x00;
  mbr[446 + 4] = 0xee;
  mbr[446 + 5] = 0xff; mbr[446 + 6] = 0xff; mbr[446 + 7] = 0xff;
  view.setUint32(446 + 8, 1, true);
  const protectedSectors = diskSectorCount - 1n;
  view.setUint32(446 + 12, Number(protectedSectors > 0xffffffffn ? 0xffffffffn : protectedSectors), true);
  mbr[510] = 0x55;
  mbr[511] = 0xaa;
  return mbr;
}

/** Menyusun lima rentang metadata GPT tanpa menulis ke perangkat apa pun. */
export function encodeGptMetadata(
  layout: GptInstallLayout,
  diskGuid: string,
  partitions: readonly GptEncodedPartition[],
): GptMetadataImage {
  if (!layout || (layout.sectorSize !== 512 && layout.sectorSize !== 4096)) throw new TypeError('Rencana GPT tidak valid');
  if (!Array.isArray(partitions) || partitions.length !== layout.partitions.length) {
    throw new RangeError('Setiap partisi dalam rencana wajib memiliki identitas dan nama');
  }
  parseGuid(diskGuid);
  const entries = buildEntries(layout.sectorSize, partitions, layout);
  const entriesCrc = crc32(entries);
  const sectors = BigInt(entries.byteLength / layout.sectorSize);
  if (layout.primaryEntriesLba + sectors > layout.firstUsableLba) throw new RangeError('Tabel entri primer bertumpang tindih dengan area partisi');
  if (layout.backupEntriesLba + sectors !== layout.backupHeaderLba) throw new RangeError('Posisi tabel entri cadangan tidak konsisten');
  const primaryHeader = buildHeader(layout.sectorSize, 1n, layout.backupHeaderLba, layout.primaryEntriesLba,
    layout.firstUsableLba, layout.lastUsableLba, diskGuid, entriesCrc);
  const backupHeader = buildHeader(layout.sectorSize, layout.backupHeaderLba, 1n, layout.backupEntriesLba,
    layout.firstUsableLba, layout.lastUsableLba, diskGuid, entriesCrc);
  const writes: GptMetadataWrite[] = [
    { lba: 0n, data: buildProtectiveMbr(layout.sectorSize, layout.diskSectorCount), purpose: 'protective-mbr' },
    { lba: layout.primaryEntriesLba, data: entries.slice(), purpose: 'primary-entries' },
    { lba: 1n, data: primaryHeader, purpose: 'primary-header' },
    { lba: layout.backupEntriesLba, data: entries.slice(), purpose: 'backup-entries' },
    { lba: layout.backupHeaderLba, data: backupHeader, purpose: 'backup-header' },
  ];
  return Object.freeze({ sectorSize: layout.sectorSize, diskGuid, writes: Object.freeze(writes.map(item => Object.freeze(item))) });
}
