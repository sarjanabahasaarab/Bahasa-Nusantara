import assert from 'node:assert/strict';
import { buatCadanganKunciArsipNAS, pulihkanCadanganKunciArsipNAS, PemulihanKunciDibatalkanError } from '../../src/host/paket/audit-paket-nas-key-backup';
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
  const sumber = new Store();
  const kunciPulihan = new Uint8Array(32).fill(91);
  await sumber.simpanKunciBaru('nas-key-recovery-366', kunciPulihan);
  const bundle = await buatCadanganKunciArsipNAS(sumber, 'nas-key-recovery-366', 'KataSandi-Pemulihan-Phase366!');
  const tujuan = new Store();
  const kunciAktifLama = new Uint8Array(32).fill(17);
  await tujuan.simpanKunciBaru('kunci-aktif-lama', kunciAktifLama);
  await tujuan.tetapkanKunciAktif('kunci-aktif-lama');
  let idDiminta = '';
  let konfirmasiDipanggil = 0;
  await assert.rejects(
    () => pulihkanCadanganKunciArsipNAS(tujuan, bundle, 'KataSandi-Pemulihan-Phase366!', async id => {
      idDiminta = id; konfirmasiDipanggil++; return false;
    }),
    error => error instanceof PemulihanKunciDibatalkanError,
  );
  assert.equal(idDiminta, 'nas-key-recovery-366');
  assert.equal(konfirmasiDipanggil, 1);
  assert.equal(tujuan.keys.has('nas-key-recovery-366'), false);
  assert.equal(tujuan.active, 'kunci-aktif-lama');
  assert.deepEqual(tujuan.keys.get('kunci-aktif-lama'), kunciAktifLama);

  const hasil = await pulihkanCadanganKunciArsipNAS(tujuan, bundle, 'KataSandi-Pemulihan-Phase366!', async id => id === 'nas-key-recovery-366');
  assert.deepEqual(hasil, { berhasil: true, id: 'nas-key-recovery-366', aktif: false });
  assert.equal(tujuan.active, 'kunci-aktif-lama');
  assert.deepEqual(tujuan.keys.get('nas-key-recovery-366'), kunciPulihan);

  const sebelum = new Uint8Array(tujuan.keys.get('nas-key-recovery-366')!);
  await assert.rejects(() => pulihkanCadanganKunciArsipNAS(tujuan, bundle, 'KataSandi-Pemulihan-Phase366!', async () => true));
  assert.deepEqual(tujuan.keys.get('nas-key-recovery-366'), sebelum, 'ID yang sudah ada tidak boleh tertimpa.');
  let konfirmasiSalah = false;
  const kosong = new Store();
  await assert.rejects(() => pulihkanCadanganKunciArsipNAS(kosong, bundle, 'KataSandi-Salah-Phase366!', async () => { konfirmasiSalah = true; return true; }));
  assert.equal(konfirmasiSalah, false, 'Konfirmasi tidak boleh muncul sebelum autentikasi cadangan berhasil.');
  assert.equal(kosong.keys.size, 0);
  console.log('Fase 366: 10 pemeriksaan konfirmasi dan pemulihan aman lulus.');
}
main().catch(error => { console.error(error); process.exitCode = 1; });
