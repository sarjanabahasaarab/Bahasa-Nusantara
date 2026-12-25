/**
 * Phase 575 — pelaksana transaksi metadata GPT.
 *
 * Lapisan ini menulis hanya setelah menerima otorisasi destruktif eksplisit
 * dan identitas target yang cocok. Pemanggil wajib mengunci perangkat target
 * selama eksekusi dan menyediakan pembaca identitas dari backend perangkat.
 */
import {
  flushBlockDevice,
  validateBlockDevice,
  writeBlocks,
  type BlockDevice,
} from './block-device.js';
import {
  verifyGptMetadataReadback,
  type GptVerificationResult,
  type GptVerificationScope,
} from './gpt-readback-verifier.js';
import type { GptTransactionPlan, GptTransactionStep } from './gpt-transaction.js';

export interface GptDestructiveAuthorization {
  /** Harus berasal dari konfirmasi eksplisit UI installer, bukan default. */
  readonly confirmed: true;
  /** Identitas stabil perangkat yang ditampilkan saat konfirmasi. */
  readonly targetIdentity: string;
}

export interface GptTransactionExecutorOptions {
  readonly authorization: GptDestructiveAuthorization;
  /** Membaca ulang identitas perangkat terpilih dari backend tepercaya. */
  readonly readTargetIdentity: () => Promise<string>;
  /** Diperiksa sebelum operasi tulis pertama saja. */
  readonly isCancelled?: () => boolean;
}

export interface GptTransactionExecutionResult {
  readonly status: 'completed';
  readonly targetIdentity: string;
  readonly completedWrites: number;
  readonly attemptedWrites: number;
  readonly completedFlushes: number;
  readonly completedVerifications: number;
  readonly verifications: readonly GptVerificationResult[];
}

export class GptTransactionExecutionError extends Error {
  readonly completedWrites: number;
  readonly attemptedWrites: number;
  readonly completedFlushes: number;
  readonly completedVerifications: number;
  readonly recoveryRequired: boolean;
  constructor(
    message: string,
    progress: { writes: number; attemptedWrites: number; flushes: number; verifications: number },
    cause?: unknown,
  ) {
    super(message, cause === undefined ? undefined : { cause });
    this.name = 'GptTransactionExecutionError';
    this.completedWrites = progress.writes;
    this.attemptedWrites = progress.attemptedWrites;
    this.completedFlushes = progress.flushes;
    this.completedVerifications = progress.verifications;
    // Write yang menolak Promise masih mungkin sudah menulis sebagian data.
    this.recoveryRequired = progress.attemptedWrites > 0;
  }
}

function isWrite(step: GptTransactionStep): step is Extract<GptTransactionStep, { kind: 'write' }> {
  return step.kind === 'write';
}

function scopeFor(step: Extract<GptTransactionStep, { kind: 'verify' }>): GptVerificationScope {
  return step.scope;
}

function validatePlan(device: BlockDevice, plan: GptTransactionPlan): void {
  if (!plan || !Array.isArray(plan.steps) || plan.steps.length === 0) {
    throw new TypeError('Rencana transaksi GPT kosong atau tidak valid');
  }
  if (plan.sectorSize !== device.sectorSize || plan.capacityBytes !== device.capacityBytes) {
    throw new RangeError('Ukuran sektor atau kapasitas perangkat tidak cocok dengan rencana');
  }
  const expectedSequence = [
    'write:backup-entries', 'write:backup-header', 'flush:backup', 'verify:backup',
    'write:primary-entries', 'write:primary-header', 'flush:primary', 'verify:primary',
    'write:protective-mbr', 'flush:protective-mbr', 'verify:protective-mbr',
  ];
  const actualSequence = plan.steps.map(step => {
    if (step.kind === 'write') return `write:${step.purpose}`;
    if (step.kind === 'flush') return `flush:${step.after}`;
    return `verify:${step.scope}`;
  });
  if (actualSequence.length !== expectedSequence.length ||
      actualSequence.some((step, index) => step !== expectedSequence[index])) {
    throw new RangeError('Urutan transaksi GPT tidak sesuai protokol backup-primer-MBR');
  }
  const capacitySectors = device.capacityBytes / BigInt(device.sectorSize);
  const entryBytes = 128n * 128n;
  const entrySectors = (entryBytes + BigInt(device.sectorSize) - 1n) / BigInt(device.sectorSize);
  if (capacitySectors <= entrySectors + 3n) {
    throw new RangeError('Perangkat terlalu kecil untuk metadata GPT standar');
  }

  // Jangan hanya mempercayai planner: executor adalah batas terakhir sebelum
  // I/O destruktif, sehingga setiap tujuan tulis harus cocok dengan lokasi GPT
  // kanonis dan tidak boleh diarahkan ke sektor data partisi.
  const expectedWrites = new Map<string, { lba: bigint; byteLength: number }>([
    ['backup-entries', {
      lba: capacitySectors - 1n - entrySectors,
      byteLength: Number(entrySectors) * device.sectorSize,
    }],
    ['backup-header', { lba: capacitySectors - 1n, byteLength: device.sectorSize }],
    ['primary-entries', { lba: 2n, byteLength: Number(entrySectors) * device.sectorSize }],
    ['primary-header', { lba: 1n, byteLength: device.sectorSize }],
    ['protective-mbr', { lba: 0n, byteLength: device.sectorSize }],
  ]);

  for (const step of plan.steps) {
    if (!isWrite(step)) continue;
    const expected = expectedWrites.get(step.purpose);
    if (!expected || step.lba !== expected.lba ||
        !(step.data instanceof Uint8Array) ||
        step.data.byteLength !== expected.byteLength) {
      throw new RangeError(`Rentang ${step.purpose} tidak berada pada lokasi/ukuran metadata GPT kanonis`);
    }
    const sectors = BigInt(step.data.byteLength / device.sectorSize);
    if (step.lba < 0n || step.lba + sectors > capacitySectors) {
      throw new RangeError(`Rentang ${step.purpose} berada di luar kapasitas perangkat`);
    }
  }
}

/**
 * Menjalankan transaksi GPT secara berurutan. Setelah penulisan pertama,
 * pembatalan tidak lagi menghentikan transaksi di tengah; kegagalan dilaporkan
 * sebagai kondisi yang memerlukan pemulihan, bukan dicoba ulang otomatis.
 *
 * Catatan integrasi: readTargetIdentity harus membaca identitas aktual, dan
 * pemanggil wajib memegang exclusive lock perangkat sampai Promise selesai.
 */
export async function executeGptMetadataTransaction(
  device: BlockDevice,
  plan: GptTransactionPlan,
  options: GptTransactionExecutorOptions,
): Promise<GptTransactionExecutionResult> {
  validateBlockDevice(device);
  if (!device.writable || typeof device.write !== 'function') {
    throw new Error('Perangkat target tidak mendukung penulisan GPT');
  }
  if (typeof device.flush !== 'function') {
    throw new Error('Perangkat target tidak menyediakan flush yang wajib');
  }
  if (!options || options.authorization?.confirmed !== true ||
      typeof options.authorization.targetIdentity !== 'string' ||
      options.authorization.targetIdentity.trim().length === 0 ||
      typeof options.readTargetIdentity !== 'function') {
    throw new Error('Otorisasi destruktif dan pemeriksa identitas target wajib tersedia');
  }
  validatePlan(device, plan);

  // Ambil snapshot byte secara sinkron sebelum callback identitas pertama yang
  // melakukan await. Uint8Array tetap mutable walau objek plan dibekukan;
  // tanpa snapshot, pemanggil dapat mengubah payload ketika executor menunggu
  // backend identitas, lalu byte yang ditulis berbeda dari byte yang divalidasi.
  const executionPlan: GptTransactionPlan = Object.freeze({
    sectorSize: plan.sectorSize,
    capacityBytes: plan.capacityBytes,
    steps: Object.freeze(plan.steps.map(step => step.kind === 'write'
      ? Object.freeze({ ...step, data: step.data.slice() })
      : Object.freeze({ ...step }))),
  });

  const targetIdentity = options.authorization.targetIdentity;
  const progress = { writes: 0, attemptedWrites: 0, flushes: 0, verifications: 0 };
  const verifications: GptVerificationResult[] = [];
  const assertTargetUnchanged = async (): Promise<void> => {
    const current = await options.readTargetIdentity();
    if (current !== targetIdentity) {
      throw new Error('Identitas perangkat berubah; transaksi GPT dihentikan');
    }
  };

  try {
    await assertTargetUnchanged();
    if (options.isCancelled?.()) throw new Error('Transaksi GPT dibatalkan sebelum penulisan dimulai');

    // Jalankan hanya snapshot yang sudah divalidasi dan disalin sebelum await.
    // Data pada plan pemanggil tetap mutable meskipun objek/array luarnya dibekukan.
    for (const step of executionPlan.steps) {
      await assertTargetUnchanged();
      if (step.kind === 'write') {
        // Tandai sebelum I/O: driver dapat menulis sebagian lalu melempar error.
        progress.attemptedWrites += 1;
        // Backend menerima salinan tersendiri agar driver/DMA tidak dapat mengubah byte pembanding verifikasi.
        await writeBlocks(device, step.lba, step.data.slice());
        progress.writes += 1;
      } else if (step.kind === 'flush') {
        await flushBlockDevice(device);
        progress.flushes += 1;
      } else {
        verifications.push(await verifyGptMetadataReadback(device, executionPlan, scopeFor(step)));
        progress.verifications += 1;
      }
    }
  } catch (error) {
    throw new GptTransactionExecutionError(
      `Transaksi GPT gagal: ${error instanceof Error ? error.message : String(error)}`,
      progress,
      error,
    );
  }

  return Object.freeze({
    status: 'completed',
    targetIdentity,
    completedWrites: progress.writes,
    attemptedWrites: progress.attemptedWrites,
    completedFlushes: progress.flushes,
    completedVerifications: progress.verifications,
    verifications: Object.freeze(verifications),
  });
}
