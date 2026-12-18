/**
 * Phase 522 — pembaca tabel partisi GPT (read-only).
 * Parser ini memvalidasi CRC dan batas sebelum mengembalikan partisi.
 * Ia belum mengakses perangkat disk fisik atau menulis tabel partisi.
 */
export interface GptPartition {
  readonly index: number;
  readonly typeGuid: string;
  readonly uniqueGuid: string;
  readonly firstLba: bigint;
  readonly lastLba: bigint;
  readonly attributes: bigint;
  readonly name: string;
}
export interface GptTable {
  readonly diskGuid: string;
  readonly currentLba: bigint;
  readonly backupLba: bigint;
  readonly firstUsableLba: bigint;
  readonly lastUsableLba: bigint;
  readonly sectorSize: number;
  readonly partitions: readonly GptPartition[];
}
const SIGNATURE = 'EFI PART';
const ZERO_GUID = '00000000-0000-0000-0000-000000000000';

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
  const tail = Array.from(bytes.subarray(offset + 8, offset + 16), value => value.toString(16).padStart(2, '0')).join('');
  return `${a}-${b}-${c}-${tail.slice(0, 4)}-${tail.slice(4)}`;
}
function fail(message: string): never {
  throw new Error(`GPT tidak valid: ${message}`);
}

/** Membaca GPT dari citra disk lengkap yang sudah berada di memori. */
export function parseGpt(image: Uint8Array, sectorSize = 512): GptTable {
  if (!(image instanceof Uint8Array)) fail('citra disk harus berupa Uint8Array');
  if (sectorSize !== 512 && sectorSize !== 4096) fail('ukuran sektor harus 512 atau 4096 byte');
  if (image.byteLength < sectorSize * 3 || image.byteLength % sectorSize !== 0) fail('ukuran citra disk tidak valid');
  const sectorCount = BigInt(image.byteLength / sectorSize);
  const headerOffset = sectorSize;
  const headerSector = image.subarray(headerOffset, headerOffset + sectorSize);
  const header = new DataView(headerSector.buffer, headerSector.byteOffset, headerSector.byteLength);
  if (new TextDecoder('ascii').decode(headerSector.subarray(0, 8)) !== SIGNATURE) fail('signature EFI PART tidak ditemukan');

  const revision = header.getUint32(8, true);
  const headerSize = header.getUint32(12, true);
  const storedHeaderCrc = header.getUint32(16, true);
  if (revision < 0x00010000 || headerSize < 92 || headerSize > sectorSize) fail('revisi atau ukuran header tidak didukung');
  const headerForCrc = headerSector.slice(0, headerSize);
  new DataView(headerForCrc.buffer).setUint32(16, 0, true);
  if (crc32(headerForCrc) !== storedHeaderCrc) fail('CRC header tidak cocok');

  const currentLba = header.getBigUint64(24, true);
  const backupLba = header.getBigUint64(32, true);
  const firstUsableLba = header.getBigUint64(40, true);
  const lastUsableLba = header.getBigUint64(48, true);
  if (currentLba !== 1n || backupLba >= sectorCount || backupLba === currentLba) fail('LBA header utama/cadangan di luar rentang');
  if (firstUsableLba < 2n || lastUsableLba < firstUsableLba || lastUsableLba >= sectorCount) fail('rentang LBA yang dapat digunakan tidak valid');

  const diskGuid = guid(headerSector, 56);
  if (diskGuid === ZERO_GUID) fail('GUID disk kosong');
  const entriesLba = header.getBigUint64(72, true);
  const entryCount = header.getUint32(80, true);
  const entrySize = header.getUint32(84, true);
  const entriesCrc = header.getUint32(88, true);
  if (entryCount < 1 || entryCount > 16384 || entrySize < 128 || entrySize > 4096 || entrySize % 8 !== 0) fail('ukuran/jumlah entri partisi tidak didukung');
  const entriesBytes = entryCount * entrySize;
  if (!Number.isSafeInteger(entriesBytes)) fail('ukuran tabel partisi melampaui batas aman');
  const entriesStart = entriesLba * BigInt(sectorSize);
  const entriesEnd = entriesStart + BigInt(entriesBytes);
  if (entriesLba < 2n || entriesEnd > BigInt(image.byteLength) || entriesEnd > backupLba * BigInt(sectorSize)) fail('tabel entri partisi berada di luar rentang disk');
  const entries = image.subarray(Number(entriesStart), Number(entriesEnd));
  if (crc32(entries) !== entriesCrc) fail('CRC tabel entri tidak cocok');

  const partitions: GptPartition[] = [];
  const partitionRanges: Array<{ firstLba: bigint; lastLba: bigint; index: number }> = [];
  const seenGuids = new Set<string>();
  for (let index = 0; index < entryCount; index += 1) {
    const offset = index * entrySize;
    const typeGuid = guid(entries, offset);
    if (typeGuid === ZERO_GUID) continue;
    const uniqueGuid = guid(entries, offset + 16);
    const view = new DataView(entries.buffer, entries.byteOffset + offset, entrySize);
    const firstLba = view.getBigUint64(32, true);
    const lastLba = view.getBigUint64(40, true);
    const attributes = view.getBigUint64(48, true);
    if (uniqueGuid === ZERO_GUID || seenGuids.has(uniqueGuid)) fail(`GUID partisi kosong/duplikat pada entri ${index + 1}`);
    if (firstLba < firstUsableLba || lastLba > lastUsableLba || lastLba < firstLba) fail(`rentang LBA partisi ${index + 1} tidak valid`);
    seenGuids.add(uniqueGuid);
    partitionRanges.push({ firstLba, lastLba, index: index + 1 });
    const nameBytes = entries.subarray(offset + 56, offset + Math.min(entrySize, 128));
    let name = new TextDecoder('utf-16le').decode(nameBytes);
    name = name.replace(/\u0000+$/u, '');
    partitions.push({ index: index + 1, typeGuid, uniqueGuid, firstLba, lastLba, attributes, name });
  }
  partitionRanges.sort((a, b) => a.firstLba < b.firstLba ? -1 : a.firstLba > b.firstLba ? 1 : 0);
  for (let index = 1; index < partitionRanges.length; index += 1) {
    const previous = partitionRanges[index - 1];
    const current = partitionRanges[index];
    if (current.firstLba <= previous.lastLba) {
      fail(`partisi ${current.index} bertumpang tindih dengan partisi ${previous.index}`);
    }
  }
  return { diskGuid, currentLba, backupLba, firstUsableLba, lastUsableLba, sectorSize, partitions };
}
