/**
 * Phase 574 — verifikasi baca-balik rentang metadata GPT.
 * Hanya membaca perangkat; pemanggil memastikan write dan flush telah selesai.
 */
import { readBlocks, type BlockDevice } from './block-device.js';
import type { GptTransactionPlan, GptTransactionStep } from './gpt-transaction.js';

export type GptVerificationScope = 'backup' | 'primary' | 'protective-mbr';
export interface GptVerificationResult {
  readonly scope: GptVerificationScope;
  readonly verifiedRanges: number;
  readonly verifiedBytes: number;
  readonly verifiedLbas: readonly bigint[];
}
type WriteStep = Extract<GptTransactionStep, { kind: 'write' }>;
function isWrite(step: GptTransactionStep): step is WriteStep { return step.kind === 'write'; }
function belongsToScope(purpose: WriteStep['purpose'], scope: GptVerificationScope): boolean {
  if (scope === 'backup') return purpose === 'backup-entries' || purpose === 'backup-header';
  if (scope === 'primary') return purpose === 'primary-entries' || purpose === 'primary-header';
  return purpose === 'protective-mbr';
}

/** Membandingkan byte hasil baca perangkat dengan rentang yang direncanakan. */
export async function verifyGptMetadataReadback(
  device: BlockDevice, plan: GptTransactionPlan, scope: GptVerificationScope,
): Promise<GptVerificationResult> {
  if (!device || !plan) throw new TypeError('Perangkat dan rencana transaksi wajib tersedia');
  if (scope !== 'backup' && scope !== 'primary' && scope !== 'protective-mbr') throw new RangeError('Cakupan verifikasi GPT tidak dikenal');
  if (device.sectorSize !== plan.sectorSize) throw new RangeError('Ukuran sektor perangkat berubah');
  if (device.capacityBytes !== plan.capacityBytes) throw new RangeError('Kapasitas perangkat berubah sejak perencanaan');
  const writes = plan.steps.filter(isWrite).filter(step => belongsToScope(step.purpose, scope));
  const expectedCount = scope === 'protective-mbr' ? 1 : 2;
  if (writes.length !== expectedCount) throw new RangeError(`Rencana tidak lengkap untuk verifikasi ${scope}`);
  let verifiedBytes = 0;
  const verifiedLbas: bigint[] = [];
  for (const write of writes) {
    if (write.data.byteLength === 0 || write.data.byteLength % device.sectorSize !== 0) throw new RangeError(`Rentang ${write.purpose} bukan kelipatan sektor`);
    const sectorCount = write.data.byteLength / device.sectorSize;
    let actual: Uint8Array;
    try { actual = await readBlocks(device, write.lba, sectorCount); }
    catch (error) { throw new Error(`Gagal membaca kembali ${write.purpose} pada LBA ${write.lba}: ${String(error)}`); }
    for (let index = 0; index < write.data.byteLength; index += 1) {
      if (actual[index] !== write.data[index]) throw new Error(`Verifikasi ${write.purpose} gagal pada LBA ${write.lba}, byte relatif ${index}`);
    }
    verifiedBytes += actual.byteLength;
    verifiedLbas.push(write.lba);
  }
  return Object.freeze({ scope, verifiedRanges: writes.length, verifiedBytes, verifiedLbas: Object.freeze(verifiedLbas) });
}
