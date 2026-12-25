/** Phase 575 — uji pelaksana transaksi GPT pada perangkat memori. */
import assert from 'node:assert/strict';
import { encodeGptMetadata } from '../../src/runtime/os/storage/gpt-encoder.js';
import { planGptInstallLayout } from '../../src/runtime/os/storage/gpt-install-layout.js';
import { planGptMetadataTransaction } from '../../src/runtime/os/storage/gpt-transaction.js';
import {
  executeGptMetadataTransaction,
  GptTransactionExecutionError,
} from '../../src/runtime/os/storage/gpt-transaction-executor.js';
import type { BlockDevice } from '../../src/runtime/os/storage/block-device.js';

function fixture(sectorSize: 512 | 4096) {
  const capacityBytes = 16n * 1024n * 1024n;
  const layout = planGptInstallLayout({
    capacityBytes, sectorSize, alignmentBytes: BigInt(sectorSize),
    biosBootSizeBytes: BigInt(sectorSize), efiSystemSizeBytes: 128n * BigInt(sectorSize),
    minimumRootSizeBytes: 1024n * 1024n,
  });
  const metadata = encodeGptMetadata(layout, '01234567-89ab-cdef-8123-456789abcdef', [
    { index: 1, uniqueGuid: '10000000-0000-4000-8000-000000000001', name: 'BIOS Boot' },
    { index: 2, uniqueGuid: '20000000-0000-4000-8000-000000000002', name: 'NUSANTARA EFI' },
    { index: 3, uniqueGuid: '30000000-0000-4000-8000-000000000003', name: 'NUSANTARA OS' },
  ]);
  const plan = planGptMetadataTransaction(metadata, layout, capacityBytes, sectorSize);
  const memory = new Uint8Array(Number(capacityBytes));
  const events: string[] = [];
  let identity = 'disk-test-001';
  let failFlush = false;
  let failWriteAfterMutation = false;
  let mutateWriteBuffer = false;
  const device: BlockDevice = {
    capacityBytes, sectorSize, writable: true,
    async read(offset, length) {
      const start = Number(offset);
      return memory.slice(start, start + length);
    },
    async write(offset, data) {
      events.push(`write:${offset / BigInt(sectorSize)}`);
      memory.set(data, Number(offset));
      if (mutateWriteBuffer) data[0] ^= 0xff;
      if (failWriteAfterMutation) throw new Error('write injected failure after partial mutation');
    },
    async flush() {
      events.push('flush');
      if (failFlush) throw new Error('flush injected failure');
    },
  };
  return {
    device, plan, memory, events,
    get identity() { return identity; },
    set identity(value: string) { identity = value; },
    set failFlush(value: boolean) { failFlush = value; },
    set failWriteAfterMutation(value: boolean) { failWriteAfterMutation = value; },
    set mutateWriteBuffer(value: boolean) { mutateWriteBuffer = value; },
  };
}

for (const sectorSize of [512, 4096] as const) {
  const f = fixture(sectorSize);
  const result = await executeGptMetadataTransaction(f.device, f.plan, {
    authorization: { confirmed: true, targetIdentity: 'disk-test-001' },
    readTargetIdentity: async () => f.identity,
  });
  assert.equal(result.status, 'completed');
  assert.equal(result.completedWrites, 5);
  assert.equal(result.completedFlushes, 3);
  assert.equal(result.completedVerifications, 3);
  assert.deepEqual(f.events.map(event => event.split(':')[0]), [
    'write', 'write', 'flush', 'write', 'write', 'flush', 'write', 'flush',
  ]);
}

{
  const f = fixture(512);
  await assert.rejects(
    () => executeGptMetadataTransaction(f.device, f.plan, {
      authorization: { confirmed: true, targetIdentity: 'wrong-disk' },
      readTargetIdentity: async () => f.identity,
    }),
    /Identitas perangkat berubah/u,
  );
  assert.equal(f.events.length, 0);
}

{
  const f = fixture(512);
  await assert.rejects(
    () => executeGptMetadataTransaction(f.device, f.plan, {
      authorization: { confirmed: true, targetIdentity: 'disk-test-001' },
      readTargetIdentity: async () => f.identity,
      isCancelled: () => true,
    }),
    /dibatalkan sebelum penulisan/u,
  );
  assert.equal(f.events.length, 0);
}

{
  const f = fixture(512);
  f.failFlush = true;
  await assert.rejects(
    () => executeGptMetadataTransaction(f.device, f.plan, {
      authorization: { confirmed: true, targetIdentity: 'disk-test-001' },
      readTargetIdentity: async () => f.identity,
    }),
    error => {
      assert.ok(error instanceof GptTransactionExecutionError);
      assert.equal(error.completedWrites, 2);
      assert.equal(error.completedFlushes, 0);
      assert.equal(error.recoveryRequired, true);
      return true;
    },
  );
}


{
  const f = fixture(512);
  f.failWriteAfterMutation = true;
  await assert.rejects(
    () => executeGptMetadataTransaction(f.device, f.plan, {
      authorization: { confirmed: true, targetIdentity: 'disk-test-001' },
      readTargetIdentity: async () => f.identity,
    }),
    error => {
      assert.ok(error instanceof GptTransactionExecutionError);
      assert.equal(error.completedWrites, 0);
      assert.equal(error.attemptedWrites, 1);
      assert.equal(error.recoveryRequired, true);
      assert.ok(f.events.length > 0);
      return true;
    },
  );
}

{
  const f = fixture(512);
  const readOnly: BlockDevice = {
    capacityBytes: f.device.capacityBytes, sectorSize: 512, writable: false,
    async read(offset, length) { return f.memory.slice(Number(offset), Number(offset) + length); },
  };
  await assert.rejects(
    () => executeGptMetadataTransaction(readOnly, f.plan, {
      authorization: { confirmed: true, targetIdentity: 'disk-test-001' },
      readTargetIdentity: async () => 'disk-test-001',
    }),
    /tidak mendukung penulisan/u,
  );
}


{
  const f = fixture(512);
  const forged = {
    ...f.plan,
    steps: f.plan.steps.map(step => step.kind === 'write' && step.purpose === 'primary-entries'
      ? { ...step, lba: 64n }
      : step),
  };
  await assert.rejects(
    () => executeGptMetadataTransaction(f.device, forged, {
      authorization: { confirmed: true, targetIdentity: 'disk-test-001' },
      readTargetIdentity: async () => f.identity,
    }),
    /lokasi\/ukuran metadata GPT kanonis/u,
  );
  assert.equal(f.events.length, 0);
}

{
  const f = fixture(512);
  const forged = {
    ...f.plan,
    steps: f.plan.steps.map(step => step.kind === 'write' && step.purpose === 'backup-header'
      ? { ...step, data: new Uint8Array(1024) }
      : step),
  };
  await assert.rejects(
    () => executeGptMetadataTransaction(f.device, forged, {
      authorization: { confirmed: true, targetIdentity: 'disk-test-001' },
      readTargetIdentity: async () => f.identity,
    }),
    /lokasi\/ukuran metadata GPT kanonis/u,
  );
  assert.equal(f.events.length, 0);
}

{
  const f = fixture(512);
  const backupEntries = f.plan.steps.find(step =>
    step.kind === 'write' && step.purpose === 'backup-entries');
  assert.ok(backupEntries && backupEntries.kind === 'write');
  const expected = backupEntries.data.slice();
  let mutated = false;
  const result = await executeGptMetadataTransaction(f.device, f.plan, {
    authorization: { confirmed: true, targetIdentity: 'disk-test-001' },
    readTargetIdentity: async () => {
      if (!mutated) {
        mutated = true;
        backupEntries.data[0] ^= 0xff;
      }
      return f.identity;
    },
  });
  assert.equal(result.status, 'completed');
  assert.deepEqual(
    f.memory.slice(Number(backupEntries.lba) * 512,
      Number(backupEntries.lba) * 512 + expected.byteLength),
    expected,
  );
}

{
  const f = fixture(512);
  f.mutateWriteBuffer = true;
  const result = await executeGptMetadataTransaction(f.device, f.plan, {
    authorization: { confirmed: true, targetIdentity: 'disk-test-001' },
    readTargetIdentity: async () => f.identity,
  });
  assert.equal(result.status, 'completed');
  assert.equal(result.completedVerifications, 3);
}

console.log('[LULUS] Phase 575: executor order, 512/4096, target guard, cancellation, flush failure recovery, read-only rejection.');
