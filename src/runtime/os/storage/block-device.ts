/**
 * Phase 523 — kontrak perangkat blok lintas arsitektur.
 * Antarmuka ini belum mengandung driver PCI/AHCI/NVMe/VirtIO.
 */
export interface BlockDevice {
  readonly capacityBytes: bigint;
  readonly sectorSize: 512 | 4096;
  readonly writable: boolean;
  read(offsetBytes: bigint, lengthBytes: number): Promise<Uint8Array>;
  write?(offsetBytes: bigint, data: Uint8Array): Promise<void>;
  flush?(): Promise<void>;
}

export const MAX_BLOCK_IO_BYTES = 16 * 1024 * 1024;

export function validateBlockDevice(device: BlockDevice): void {
  if (!device || typeof device !== 'object') throw new TypeError('Perangkat blok tidak valid');
  if (device.sectorSize !== 512 && device.sectorSize !== 4096) throw new RangeError('Ukuran sektor tidak didukung');
  if (typeof device.capacityBytes !== 'bigint' || device.capacityBytes <= 0n) throw new RangeError('Kapasitas perangkat tidak valid');
  if (device.capacityBytes % BigInt(device.sectorSize) !== 0n) throw new RangeError('Kapasitas bukan kelipatan ukuran sektor');
  if (typeof device.read !== 'function') throw new TypeError('Operasi baca wajib tersedia');
  if (device.writable && typeof device.write !== 'function') throw new TypeError('Perangkat tulis wajib menyediakan operasi tulis');
}

function validateRange(device: BlockDevice, lba: bigint, sectorCount: number): bigint {
  validateBlockDevice(device);
  if (typeof lba !== 'bigint' || lba < 0n) throw new RangeError('LBA tidak valid');
  if (!Number.isSafeInteger(sectorCount) || sectorCount <= 0) throw new RangeError('Jumlah sektor tidak valid');
  const byteLength = sectorCount * device.sectorSize;
  if (!Number.isSafeInteger(byteLength) || byteLength > MAX_BLOCK_IO_BYTES) throw new RangeError('Permintaan I/O melampaui batas');
  const offset = lba * BigInt(device.sectorSize);
  const end = offset + BigInt(byteLength);
  if (end > device.capacityBytes || end < offset) throw new RangeError('Akses melewati kapasitas perangkat');
  return offset;
}

/** Membaca sejumlah sektor penuh; hasil pendek selalu dianggap kegagalan. */
export async function readBlocks(device: BlockDevice, lba: bigint, sectorCount: number): Promise<Uint8Array> {
  const offset = validateRange(device, lba, sectorCount);
  const expected = sectorCount * device.sectorSize;
  const result = await device.read(offset, expected);
  if (!(result instanceof Uint8Array) || result.byteLength !== expected) throw new Error('Pembacaan perangkat blok tidak lengkap');
  return result;
}

/** Menulis hanya ke perangkat yang secara eksplisit menyatakan dapat ditulis. */
export async function writeBlocks(device: BlockDevice, lba: bigint, data: Uint8Array): Promise<void> {
  validateBlockDevice(device);
  if (!device.writable || typeof device.write !== 'function') throw new Error('Perangkat hanya-baca');
  if (!(data instanceof Uint8Array) || data.byteLength === 0 || data.byteLength % device.sectorSize !== 0) {
    throw new RangeError('Data tulis harus berisi sektor penuh');
  }
  const sectorCount = data.byteLength / device.sectorSize;
  const offset = validateRange(device, lba, sectorCount);
  await device.write(offset, data);
}

export async function flushBlockDevice(device: BlockDevice): Promise<void> {
  validateBlockDevice(device);
  if (!device.writable) return;
  if (typeof device.flush !== 'function') throw new Error('Perangkat tulis wajib menyediakan flush');
  await device.flush();
}
