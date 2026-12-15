import assert from 'node:assert/strict';
import { buatCadanganKunciArsipNAS, pulihkanCadanganKunciArsipNAS } from '../../src/host/paket/audit-paket-nas-key-backup';
import type { PenyimpananSiklusKunciNAS } from '../../src/host/paket/audit-paket-nas-key-lifecycle';
import type { KunciArsipAuditNAS } from '../../src/host/paket/audit-paket-nas-crypto';

class Store implements PenyimpananSiklusKunciNAS {
  keys = new Map<string, Uint8Array>();
  active = '';
  async simpanKunciBaru(id: string, kunci: Uint8Array) {
    if (this.keys.has(id)) throw new Error('ID sudah ada');
    this.keys.set(id, new Uint8Array(kunci));
  }
  async tetapkanKunciAktif(id: string) { if (!this.keys.has(id)) throw new Error('Tidak ada'); this.active = id; }
  async ambilKunciAktif(): Promise<KunciArsipAuditNAS> {
    const kunci = this.keys.get(this.active); if (!kunci) throw new Error('Tidak ada');
    return { id: this.active, kunci: new Uint8Array(kunci) };
  }
  async ambilKunci(id: string): Promise<KunciArsipAuditNAS | null> {
    const kunci = this.keys.get(id); return kunci ? { id, kunci: new Uint8Array(kunci) } : null;
  }
}
async function main() {
  const asal = new Store(); const raw = new Uint8Array(32).fill(73);
  await asal.simpanKunciBaru('audit-key-361', raw); await asal.tetapkanKunciAktif('audit-key-361');
  const bundle = await buatCadanganKunciArsipNAS(asal, 'audit-key-361', 'KataSandi-Pemulihan-361!');
  assert.ok(bundle.includes('nusantara-nas-key-backup'));
  assert.ok(!bundle.includes(Buffer.from(raw).toString('base64')));
  const tujuan = new Store();
  await assert.rejects(() => pulihkanCadanganKunciArsipNAS(tujuan, bundle, 'Salah-KataSandi-000!'));
  assert.equal(tujuan.keys.size, 0);
  const hasil = await pulihkanCadanganKunciArsipNAS(tujuan, bundle, 'KataSandi-Pemulihan-361!');
  assert.deepEqual(hasil, { berhasil: true, id: 'audit-key-361', aktif: false });
  assert.equal(tujuan.active, '');
  assert.deepEqual(tujuan.keys.get('audit-key-361'), raw);
  await assert.rejects(() => pulihkanCadanganKunciArsipNAS(tujuan, bundle, 'KataSandi-Pemulihan-361!'));
  await assert.rejects(() => buatCadanganKunciArsipNAS(asal, 'audit-key-361', 'pendek'));
  await assert.rejects(() => pulihkanCadanganKunciArsipNAS(tujuan, '{', 'KataSandi-Pemulihan-361!'));
  console.log('Fase 361: 8 pemeriksaan cadangan dan pemulihan kunci NAS lulus.');
}
main().catch(error => { console.error(error); process.exitCode = 1; });
