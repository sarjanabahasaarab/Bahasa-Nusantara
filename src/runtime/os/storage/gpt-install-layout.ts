/**
 * Phase 571 — perencana tata letak instalasi GPT yang tidak melakukan I/O.
 *
 * Menghasilkan rencana partisi BIOS boot + EFI System + root Linux.
 * Modul ini murni: tidak menulis GPT, tidak memformat filesystem, dan tidak
 * menyalin rootfs. Penulis GPT hanya boleh dibuat pada phase terpisah setelah
 * backend block-device fisik dan konfirmasi destruktif tersedia.
 */
export interface GptInstallLayoutOptions {
  readonly capacityBytes: bigint;
  readonly sectorSize: 512 | 4096;
  readonly alignmentBytes?: bigint;
  readonly biosBootSizeBytes?: bigint;
  readonly efiSystemSizeBytes?: bigint;
  readonly minimumRootSizeBytes?: bigint;
}

export interface GptInstallPartition {
  readonly role: 'bios-boot' | 'efi-system' | 'root';
  readonly index: number;
  readonly typeGuid: string;
  readonly firstLba: bigint;
  readonly lastLba: bigint;
  readonly sectorCount: bigint;
  readonly sizeBytes: bigint;
}

export interface GptInstallLayout {
  readonly sectorSize: 512 | 4096;
  readonly diskSectorCount: bigint;
  readonly alignmentSectors: bigint;
  readonly primaryEntriesLba: 2n;
  readonly backupHeaderLba: bigint;
  readonly backupEntriesLba: bigint;
  readonly firstUsableLba: bigint;
  readonly lastUsableLba: bigint;
  readonly partitions: readonly GptInstallPartition[];
}

const GPT_ENTRY_COUNT = 128n;
const GPT_ENTRY_SIZE = 128n;
const BIOS_BOOT_GUID = '21686148-6449-6e6f-744e-656564454649';
const EFI_SYSTEM_GUID = 'c12a7328-f81f-11d2-ba4b-00a0c93ec93b';
const LINUX_FILESYSTEM_GUID = '0fc63daf-8483-4772-8e79-3d69d8477de4';
const DEFAULT_ALIGNMENT = 1024n * 1024n;
const DEFAULT_BIOS_BOOT_SIZE = 2n * 1024n * 1024n;
const DEFAULT_EFI_SIZE = 512n * 1024n * 1024n;
const DEFAULT_MIN_ROOT_SIZE = 1024n * 1024n * 1024n;

function ceilDiv(value: bigint, divisor: bigint): bigint {
  return (value + divisor - 1n) / divisor;
}

function alignUp(value: bigint, alignment: bigint): bigint {
  return ceilDiv(value, alignment) * alignment;
}

function requirePositive(name: string, value: bigint): void {
  if (typeof value !== 'bigint' || value <= 0n) {
    throw new RangeError(`${name} harus berupa bilangan byte positif`);
  }
}

/**
 * Merencanakan partisi GPT tanpa menyentuh perangkat penyimpanan.
 * Ukuran partisi EFI/BIOS boot dapat diubah untuk pengujian atau profil lain.
 */
export function planGptInstallLayout(options: GptInstallLayoutOptions): GptInstallLayout {
  if (!options || typeof options !== 'object') throw new TypeError('Opsi tata letak GPT wajib diisi');
  const { capacityBytes, sectorSize } = options;
  if (sectorSize !== 512 && sectorSize !== 4096) throw new RangeError('Ukuran sektor harus 512 atau 4096 byte');
  requirePositive('Kapasitas disk', capacityBytes);
  if (capacityBytes % BigInt(sectorSize) !== 0n) throw new RangeError('Kapasitas disk harus kelipatan ukuran sektor');

  const alignmentBytes = options.alignmentBytes ?? DEFAULT_ALIGNMENT;
  const biosBootSizeBytes = options.biosBootSizeBytes ?? DEFAULT_BIOS_BOOT_SIZE;
  const efiSystemSizeBytes = options.efiSystemSizeBytes ?? DEFAULT_EFI_SIZE;
  const minimumRootSizeBytes = options.minimumRootSizeBytes ?? DEFAULT_MIN_ROOT_SIZE;
  requirePositive('Batas penyelarasan', alignmentBytes);
  requirePositive('Ukuran BIOS boot', biosBootSizeBytes);
  requirePositive('Ukuran EFI System', efiSystemSizeBytes);
  requirePositive('Ukuran minimum root', minimumRootSizeBytes);
  if (alignmentBytes % BigInt(sectorSize) !== 0n) throw new RangeError('Batas penyelarasan harus kelipatan ukuran sektor');

  const sectorBytes = BigInt(sectorSize);
  const diskSectorCount = capacityBytes / sectorBytes;
  const entryTableBytes = GPT_ENTRY_COUNT * GPT_ENTRY_SIZE;
  const entryTableSectors = ceilDiv(entryTableBytes, sectorBytes);
  const backupHeaderLba = diskSectorCount - 1n;
  const backupEntriesLba = backupHeaderLba - entryTableSectors;
  const firstUsableLba = 2n + entryTableSectors;
  const lastUsableLba = backupEntriesLba - 1n;
  if (lastUsableLba <= firstUsableLba) throw new RangeError('Disk terlalu kecil untuk metadata GPT');

  const alignmentSectors = alignmentBytes / sectorBytes;
  const biosSectors = ceilDiv(biosBootSizeBytes, sectorBytes);
  const efiSectors = ceilDiv(efiSystemSizeBytes, sectorBytes);
  const minimumRootSectors = ceilDiv(minimumRootSizeBytes, sectorBytes);

  const biosStart = alignUp(firstUsableLba, alignmentSectors);
  const biosEnd = biosStart + biosSectors - 1n;
  const efiStart = alignUp(biosEnd + 1n, alignmentSectors);
  const efiEnd = efiStart + efiSectors - 1n;
  const rootStart = alignUp(efiEnd + 1n, alignmentSectors);
  const rootEnd = lastUsableLba;
  if (rootEnd < rootStart || rootEnd - rootStart + 1n < minimumRootSectors) {
    throw new RangeError('Disk tidak cukup untuk BIOS boot, EFI System, dan root minimum');
  }

  const makePartition = (
    role: GptInstallPartition['role'],
    index: number,
    typeGuid: string,
    firstLba: bigint,
    lastLba: bigint,
  ): GptInstallPartition => {
    const sectorCount = lastLba - firstLba + 1n;
    return Object.freeze({
      role, index, typeGuid, firstLba, lastLba, sectorCount,
      sizeBytes: sectorCount * sectorBytes,
    });
  };

  const partitions = Object.freeze([
    makePartition('bios-boot', 1, BIOS_BOOT_GUID, biosStart, biosEnd),
    makePartition('efi-system', 2, EFI_SYSTEM_GUID, efiStart, efiEnd),
    makePartition('root', 3, LINUX_FILESYSTEM_GUID, rootStart, rootEnd),
  ]);

  return Object.freeze({
    sectorSize,
    diskSectorCount,
    alignmentSectors,
    primaryEntriesLba: 2n,
    backupHeaderLba,
    backupEntriesLba,
    firstUsableLba,
    lastUsableLba,
    partitions,
  });
}
