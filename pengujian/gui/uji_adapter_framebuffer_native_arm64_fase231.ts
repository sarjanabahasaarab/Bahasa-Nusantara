import { strict as assert } from 'node:assert';
import {
  AdapterFramebufferNativeARM64,
  BATAS_PERINTAH_BRIDGE_ARM64,
  KesalahanAdapterFramebufferARM64,
  PerintahGambarABIARM64,
} from '../../src/gui/platform/arm64-native-framebuffer-adapter';

async function main(): Promise<void> {
  let leaseAktif = true;
  const calls: Array<{ handle: number; commands: readonly PerintahGambarABIARM64[] }> = [];
  let versi = 1;
  const binding = {
    versiABI: () => versi,
    execute: (handle: number, commands: readonly PerintahGambarABIARM64[]) => {
      calls.push({ handle, commands });
      return { status: 0, commandsProcessed: commands.length, pixelsWritten: commands.length, surfaceStatus: 0 };
    },
  };
  const adapter = new AdapterFramebufferNativeARM64(binding, 7, { masihAktif: () => leaseAktif });
  const input = [{ kind: 'pixel' as const, x: 2, y: 3, red: 10, green: 20, blue: 30, alpha: 255 }];
  const hasil = await adapter.kirim(input);
  assert.equal(hasil.commandsProcessed, 1);
  assert.equal(calls[0].handle, 7);
  assert.equal(calls[0].commands[0].kind, 1);
  assert.equal(Object.isFrozen(calls[0].commands), true);

  const rectangle = await adapter.kirim([{
    kind: 'fill-rect', x: -1, y: 0, width: 3, height: 2,
    red: 1, green: 2, blue: 3, alpha: 4,
  }]);
  assert.equal(rectangle.commandsProcessed, 1);
  assert.equal(calls[1].commands[0].kind, 2);

  await assert.rejects(
    () => adapter.kirim([{ kind: 'pixel', x: -1, y: 0, red: 1, green: 2, blue: 3, alpha: 4 }]),
    (error: unknown) => error instanceof KesalahanAdapterFramebufferARM64 && error.kode === 'PERINTAH_TIDAK_VALID'
  );
  await assert.rejects(
    () => adapter.kirim([{ kind: 'fill-rect', x: 0, y: 0, width: 0, height: 1, red: 1, green: 2, blue: 3, alpha: 4 }]),
    (error: unknown) => error instanceof KesalahanAdapterFramebufferARM64 && error.kode === 'PERINTAH_TIDAK_VALID'
  );
  await assert.rejects(
    () => adapter.kirim(Array.from({ length: BATAS_PERINTAH_BRIDGE_ARM64 + 1 }, () =>
      ({ kind: 'pixel' as const, x: 0, y: 0, red: 1, green: 2, blue: 3, alpha: 4 })
    )),
    (error: unknown) => error instanceof KesalahanAdapterFramebufferARM64 && error.kode === 'BATCH_TERLALU_BESAR'
  );

  leaseAktif = false;
  await assert.rejects(
    () => adapter.kirim(input),
    (error: unknown) => error instanceof KesalahanAdapterFramebufferARM64 && error.kode === 'LEASE_TIDAK_AKTIF'
  );
  leaseAktif = true;
  await adapter.tutup();
  assert.equal(adapter.status(), 'ditutup');
  await assert.rejects(
    () => adapter.kirim(input),
    (error: unknown) => error instanceof KesalahanAdapterFramebufferARM64 && error.kode === 'ADAPTER_DITUTUP'
  );

  assert.throws(
    () => new AdapterFramebufferNativeARM64(binding, 0, { masihAktif: () => true }),
    /Handle/
  );
  assert.throws(
    () => new AdapterFramebufferNativeARM64({ ...binding, versiABI: () => 99 }, 1, { masihAktif: () => true }),
    (error: unknown) => error instanceof KesalahanAdapterFramebufferARM64 && error.kode === 'ABI_TIDAK_COCOK'
  );
  assert.throws(
    () => new AdapterFramebufferNativeARM64(binding, 1, { masihAktif: () => false }),
    (error: unknown) => error instanceof KesalahanAdapterFramebufferARM64 && error.kode === 'LEASE_TIDAK_AKTIF'
  );

  console.log('Phase 231 ARM64 native framebuffer adapter: 11 assertions passed');
}
void main();
