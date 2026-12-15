import assert from 'node:assert/strict';
import {
  buatPenyimpananSiklusKunciLinux,
  buatPenyimpananSiklusKunciWindows,
  buatPenyimpananSiklusKunciMacOS,
  type NativeKeyLifecycleNAS,
} from '../../src/host/paket/audit-paket-nas-key-lifecycle-native';
import { buatPengelolaSiklusKunciNAS } from '../../src/host/paket/audit-paket-nas-key-lifecycle';
import type { KunciArsipAuditNAS } from '../../src/host/paket/audit-paket-nas-crypto';

class NativeUji implements NativeKeyLifecycleNAS {
  items = new Map<string, Uint8Array>();
  aktif = '';
  async simpanKunciBaru(id: string, material: Uint8Array) {
    if (this.items.has(id)) throw new Error('already exists');
    this.items.set(id, new Uint8Array(material));
  }
  async tetapkanKunciAktifAtomik(id: string) {
    if (!this.items.has(id)) throw new Error('missing key');
    this.aktif = id;
  }
  async bacaKunciAktif(): Promise<KunciArsipAuditNAS> {
    const value = this.items.get(this.aktif);
    if (!value) throw new Error('no active key');
    return { id: this.aktif, kunci: new Uint8Array(value) };
  }
  async bacaKunci(id: string): Promise<KunciArsipAuditNAS | null> {
    const value = this.items.get(id);
    return value ? { id, kunci: new Uint8Array(value) } : null;
  }
}

async function main() {
  for (const [platform, factory] of [
    ['linux', buatPenyimpananSiklusKunciLinux],
    ['win32', buatPenyimpananSiklusKunciWindows],
    ['darwin', buatPenyimpananSiklusKunciMacOS],
  ] as const) {
    const native = new NativeUji();
    const storage = factory(native, platform);
    let n = 0;
    const manager = buatPengelolaSiklusKunciNAS(storage, () => 'phase358-' + (++n), () => new Uint8Array(32).fill(n + 7));
    const first = await manager.buatDanAktifkan();
    const second = await manager.buatDanAktifkan();
    assert.equal((await manager.status()).idAktif, second.id);
    assert.equal((await manager.periksaKunciArsip(first.id)).tersedia, true);
    await manager.aktifkanKunciTersimpan(first.id);
    assert.equal((await manager.status()).idAktif, first.id);
    assert.equal(native.items.size, 2);
    await assert.rejects(async () => await factory(native, platform === 'linux' ? 'darwin' : 'linux'));
  }

  const native = new NativeUji();
  const storage = buatPenyimpananSiklusKunciLinux(native, 'linux');
  const manager = buatPengelolaSiklusKunciNAS(storage, () => 'duplikat', () => new Uint8Array(32).fill(3));
  await manager.buatDanAktifkan();
  await assert.rejects(() => manager.buatDanAktifkan());
  await assert.rejects(() => storage.tetapkanKunciAktif('../bad'));
  const invalid: NativeKeyLifecycleNAS = {
    async simpanKunciBaru() {},
    async tetapkanKunciAktifAtomik() {},
    async bacaKunciAktif() { return { id: 'bad', kunci: new Uint8Array(12) }; },
    async bacaKunci() { return null; },
  };
  const invalidStorage = buatPenyimpananSiklusKunciLinux(invalid, 'linux');
  await assert.rejects(() => invalidStorage.ambilKunciAktif());
  console.log('Fase 358: 17 pemeriksaan bridge native lifecycle lulus.');
}
main().catch(error => { console.error(error); process.exitCode = 1; });
