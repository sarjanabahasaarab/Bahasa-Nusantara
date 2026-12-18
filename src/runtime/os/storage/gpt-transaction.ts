/**
 * Phase 573 — perencana urutan transaksi metadata GPT.
 *
 * Modul ini murni dan tidak melakukan I/O. Rencana menulis GPT cadangan lebih
 * dahulu, lalu GPT primer, dan protective MBR paling akhir. Setiap batas
 * flush dan verifikasi baca-balik dinyatakan eksplisit untuk pelaksana nanti.
 */
import type { GptInstallLayout } from './gpt-install-layout.js';
import type { GptMetadataImage, GptMetadataWrite } from './gpt-encoder.js';

export type GptTransactionStep =
  | { readonly kind: 'write'; readonly purpose: GptMetadataWrite['purpose']; readonly lba: bigint; readonly data: Uint8Array }
  | { readonly kind: 'flush'; readonly after: 'backup' | 'primary' | 'protective-mbr' }
  | { readonly kind: 'verify'; readonly scope: 'backup' | 'primary' | 'protective-mbr' };

export interface GptTransactionPlan {
  readonly sectorSize: number;
  readonly capacityBytes: bigint;
  readonly steps: readonly GptTransactionStep[];
}

const ENTRY_BYTES = 128n * 128n;

function requireWrite(writes: readonly GptMetadataWrite[], purpose: GptMetadataWrite['purpose']): GptMetadataWrite {
  const matches = writes.filter(item => item.purpose === purpose);
  if (matches.length !== 1) throw new RangeError(`Metadata wajib memiliki tepat satu rentang ${purpose}`);
  return matches[0];
}

/**
 * Membuat urutan aman secara struktural; bukan pelaksana penulisan disk.
 * Kapasitas dan ukuran sektor harus berasal dari perangkat yang telah dipilih
 * serta diperiksa ulang oleh installer tepat sebelum operasi destruktif.
 */
export function planGptMetadataTransaction(
  metadata: GptMetadataImage,
  layout: GptInstallLayout,
  expectedCapacityBytes: bigint,
  expectedSectorSize: number,
): GptTransactionPlan {
  if (!metadata || !layout || !Array.isArray(metadata.writes)) throw new TypeError('Metadata dan tata letak GPT wajib tersedia');
  if (metadata.sectorSize !== layout.sectorSize || metadata.sectorSize !== expectedSectorSize) {
    throw new RangeError('Ukuran sektor metadata, rencana, dan perangkat harus sama');
  }
  const capacityBytes = layout.diskSectorCount * BigInt(layout.sectorSize);
  if (expectedCapacityBytes !== capacityBytes) throw new RangeError('Kapasitas perangkat berubah atau tidak cocok dengan rencana');
  if (metadata.writes.length !== 5) throw new RangeError('Transaksi GPT harus memiliki lima rentang metadata');

  const backupEntries = requireWrite(metadata.writes, 'backup-entries');
  const backupHeader = requireWrite(metadata.writes, 'backup-header');
  const primaryEntries = requireWrite(metadata.writes, 'primary-entries');
  const primaryHeader = requireWrite(metadata.writes, 'primary-header');
  const protectiveMbr = requireWrite(metadata.writes, 'protective-mbr');
  const sectorSize = metadata.sectorSize;
  const entrySectors = Number((ENTRY_BYTES + BigInt(sectorSize) - 1n) / BigInt(sectorSize));
  const expected = [
    [protectiveMbr, 0n, 1, 'protective-mbr'],
    [primaryEntries, layout.primaryEntriesLba, entrySectors, 'primary-entries'],
    [primaryHeader, 1n, 1, 'primary-header'],
    [backupEntries, layout.backupEntriesLba, entrySectors, 'backup-entries'],
    [backupHeader, layout.backupHeaderLba, 1, 'backup-header'],
  ] as const;

  for (const [write, lba, sectors, purpose] of expected) {
    if (write.lba !== lba || write.data.byteLength !== sectors * sectorSize) {
      throw new RangeError(`Rentang ${purpose} tidak sesuai dengan tata letak GPT`);
    }
    if (write.lba < 0n || write.lba + BigInt(sectors) > layout.diskSectorCount) {
      throw new RangeError(`Rentang ${purpose} berada di luar kapasitas perangkat`);
    }
  }

  const extents = expected.map(([write, , sectors]) => ({
    start: write.lba,
    end: write.lba + BigInt(sectors),
    purpose: write.purpose,
  })).sort((a, b) => a.start < b.start ? -1 : a.start > b.start ? 1 : 0);
  for (let index = 1; index < extents.length; index += 1) {
    if (extents[index].start < extents[index - 1].end) {
      throw new RangeError(`Rentang GPT bertumpang tindih: ${extents[index - 1].purpose} dan ${extents[index].purpose}`);
    }
  }

  const write = (item: GptMetadataWrite): GptTransactionStep => Object.freeze({
    kind: 'write', purpose: item.purpose, lba: item.lba, data: item.data.slice(),
  });
  const steps: GptTransactionStep[] = [
    write(backupEntries),
    write(backupHeader),
    Object.freeze({ kind: 'flush', after: 'backup' }),
    Object.freeze({ kind: 'verify', scope: 'backup' }),
    write(primaryEntries),
    write(primaryHeader),
    Object.freeze({ kind: 'flush', after: 'primary' }),
    Object.freeze({ kind: 'verify', scope: 'primary' }),
    write(protectiveMbr),
    Object.freeze({ kind: 'flush', after: 'protective-mbr' }),
    Object.freeze({ kind: 'verify', scope: 'protective-mbr' }),
  ];
  return Object.freeze({ sectorSize, capacityBytes, steps: Object.freeze(steps) });
}
