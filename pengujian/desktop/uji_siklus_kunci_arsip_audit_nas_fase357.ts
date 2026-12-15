import assert from 'node:assert/strict';
import { buatPengelolaSiklusKunciNAS, type PenyimpananSiklusKunciNAS } from '../../src/host/paket/audit-paket-nas-key-lifecycle';
import type { KunciArsipAuditNAS } from '../../src/host/paket/audit-paket-nas-crypto';

class PenyimpananUji implements PenyimpananSiklusKunciNAS {
  readonly kunci = new Map<string, Uint8Array>();
  aktif = '';
  async simpanKunciBaru(id: string, material: Uint8Array): Promise<void> {
    if (this.kunci.has(id)) throw new Error('ID sudah digunakan');
    this.kunci.set(id, new Uint8Array(material));
  }
  async tetapkanKunciAktif(id: string): Promise<void> {
    if (!this.kunci.has(id)) throw new Error('Kunci tidak ditemukan');
    this.aktif = id;
  }
  async ambilKunciAktif(): Promise<KunciArsipAuditNAS> {
    const k = this.kunci.get(this.aktif);
    if (!k) throw new Error('Belum ada kunci aktif');
    return { id: this.aktif, kunci: new Uint8Array(k) };
  }
  async ambilKunci(id: string): Promise<KunciArsipAuditNAS | null> {
    const k = this.kunci.get(id);
    return k ? { id, kunci: new Uint8Array(k) } : null;
  }
}

async function main() {
  let nomor = 0;
  const store = new PenyimpananUji();
  const manager = buatPengelolaSiklusKunciNAS(
    store,
    () => 'uji-kunci-' + (++nomor),
    () => new Uint8Array(32).fill(nomor + 1),
  );
  const pertama = await manager.buatDanAktifkan();
  assert.equal(pertama.berhasil, true);
  assert.equal((await manager.status()).idAktif, pertama.id);
  assert.equal(store.kunci.get(pertama.id)?.length, 32);
  const kedua = await manager.buatDanAktifkan();
  assert.notEqual(kedua.id, pertama.id);
  assert.equal((await manager.status()).idAktif, kedua.id);
  assert.equal((await manager.periksaKunciArsip(pertama.id)).tersedia, true);
  assert.equal((await manager.periksaKunciArsip(kedua.id)).tersedia, true);
  await manager.aktifkanKunciTersimpan(pertama.id);
  assert.equal((await manager.status()).idAktif, pertama.id);
  assert.equal(store.kunci.size, 2);
  await assert.rejects(() => manager.aktifkanKunciTersimpan('tidak-ada'));
  await assert.rejects(() => manager.periksaKunciArsip('../buruk'));
  const invalidStore = new PenyimpananUji();
  await assert.rejects(() => buatPengelolaSiklusKunciNAS(invalidStore, () => 'id-invalid', () => new Uint8Array(31)).buatDanAktifkan());
  const duplicate = buatPengelolaSiklusKunciNAS(store, () => pertama.id, () => new Uint8Array(32).fill(9));
  await assert.rejects(() => duplicate.buatDanAktifkan());
  assert.equal((await manager.status()).idAktif, pertama.id);
  console.log('Fase 357: 11 pemeriksaan siklus kunci lulus.');
}
main().catch(error => { console.error(error); process.exitCode = 1; });
