import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { buatHostPaketNAS } from '../../src/host/paket/host-paket-nas';
import type { MesinPaketHostNAS } from '../../src/paket/nas-host-service';
import type { KunciArsipAuditNAS } from '../../src/host/paket/audit-paket-nas-crypto';

async function utama() {
  const records = new Map<string, Uint8Array>([['kunci-uji-365', new Uint8Array(32).fill(65)]]);
  const metadata: { value: { terakhirDisimpanPada: string; idKunci: string; ukuranByte: number; sha256: string } | null } = { value: null };
  let bundleDisimpan = '';
  let integritas: 'terverifikasi' | 'hilang' | 'berubah' | 'tidak_dapat_diperiksa' = 'terverifikasi';
  const native = {
    async simpanKunciBaru(id: string, material: Uint8Array) { if (records.has(id)) throw new Error('ID sudah ada'); records.set(id, new Uint8Array(material)); },
    async tetapkanKunciAktifAtomik(id: string) { if (!records.has(id)) throw new Error('Kunci tidak ditemukan'); },
    async bacaKunciAktif(): Promise<KunciArsipAuditNAS> { const k = records.get('kunci-uji-365'); if (!k) throw new Error('Tidak ada'); return { id: 'kunci-uji-365', kunci: new Uint8Array(k) }; },
    async bacaKunci(id: string): Promise<KunciArsipAuditNAS | null> { const k = records.get(id); return k ? { id, kunci: new Uint8Array(k) } : null; },
  };
  const mesin: MesinPaketHostNAS = {
    async pilihPaketNAS() { return null; }, async periksaPaketNAS() { throw new Error('Tidak dipakai'); },
    async pasangPaketNAS() { throw new Error('Tidak dipakai'); }, async daftarAplikasiNAS() { return []; },
    async hapusPaketNAS() { return { sukses: true, pesan: 'OK' }; },
  };
  const host = buatHostPaketNAS({
    pilihBerkasNative: async () => null, otorisasiAdministrator: async () => true,
    otorisasiKelolaAudit: async () => true, catatAuditPersisten: async () => undefined,
    direktoriAplikasi: '/host/apps', lokasiTrustStore: '/host/trust.json', targetHost: 'pc-x86_64', mesinUji: mesin,
    penyimpananSiklusKunciArsipAudit: { platform: 'linux', native },
    simpanCadanganKunciNative: async (_nama, isi) => { bundleDisimpan = isi; return true; },
    catatMetadataCadanganKunciNative: async nilai => { metadata.value = nilai; return true; },
    statusCadanganKunciNative: async () => metadata.value ? { tersedia: true, ...metadata.value } : { tersedia: false },
    verifikasiCadanganKunciNative: async () => integritas,
  });
  const hasil = await host.nas.cadangkanKunciArsipAudit({ id: 'kunci-uji-365', kataSandi: 'KataSandi-Uji-Phase365!' }) as { berhasil: boolean; metadataTercatat: boolean };
  assert.equal(hasil.berhasil, true);
  assert.equal(hasil.metadataTercatat, true);
  assert.ok(metadata.value);
  assert.equal(metadata.value.sha256, createHash('sha256').update(bundleDisimpan, 'utf8').digest('hex'));
  const bacaStatus = () => host.nas.statusCadanganKunciArsipAudit() as Promise<{ berhasil: boolean; tersedia: boolean; integritas: string }>;
  assert.equal((await bacaStatus()).integritas, 'terverifikasi');
  integritas = 'berubah'; assert.equal((await bacaStatus()).integritas, 'berubah');
  integritas = 'hilang'; assert.equal((await bacaStatus()).integritas, 'hilang');
  integritas = 'tidak_dapat_diperiksa'; assert.equal((await bacaStatus()).integritas, 'tidak_dapat_diperiksa');
  const tanpaHash = buatHostPaketNAS({
    pilihBerkasNative: async () => null, otorisasiAdministrator: async () => true,
    otorisasiKelolaAudit: async () => true, catatAuditPersisten: async () => undefined,
    direktoriAplikasi: '/host/apps', lokasiTrustStore: '/host/trust.json', targetHost: 'pc-x86_64', mesinUji: mesin,
    statusCadanganKunciNative: async () => ({ tersedia: true, terakhirDisimpanPada: new Date().toISOString(), idKunci: 'kunci-lama', ukuranByte: 100 }),
    verifikasiCadanganKunciNative: async () => 'terverifikasi',
  });
  const statusLama = await tanpaHash.nas.statusCadanganKunciArsipAudit() as { integritas: string };
  assert.equal(statusLama.integritas, 'tidak_dapat_diperiksa', 'Metadata lama tanpa hash tidak boleh dianggap valid.');
  console.log('Fase 365: 8 pemeriksaan integritas cadangan lulus.');
}
void utama().catch(error => { console.error(error); process.exitCode = 1; });
