import assert from 'node:assert/strict';
import { bacaKesiapanHostNASDesktop } from '../../src/desktop/settings/layanan-operasi-nas';
type LingkunganUji = { window?: unknown };
const lingkungan = globalThis as unknown as LingkunganUji;
const lama = lingkungan.window;
const fungsiNAS = { pratinjauPemasangan: async () => ({}), periksaDependensi: async () => ({}), pasangDenganValidasiDependensi: async () => ({}), hapus: async () => ({}) };
const kemampuanLengkap = { pemilihBerkasNative: true, otorisasiAdministrator: true, auditPersisten: true, direktoriTerlindungi: true, trustStoreTerlindungi: true, verifikasiDependensi: true, jurnalTransaksi: true, pemulihanOtomatis: true, isolasiPaket: true, validasiDependensiSaatCommit: true };
async function utama() {
  try {
    Reflect.deleteProperty(lingkungan, 'window');
    assert.equal((await bacaKesiapanHostNASDesktop()).tersedia, false, 'SSR harus gagal tertutup');
    lingkungan.window = { nusantaraNative: { versiApi: 1, nas: fungsiNAS } };
    assert.equal((await bacaKesiapanHostNASDesktop()).tersedia, false, 'Tanpa pemeriksaan status operasi tetap terkunci');
    lingkungan.window = { nusantaraNative: { versiApi: 1, nas: fungsiNAS, status: async () => ({ tersedia: true, api: 1, kemampuan: kemampuanLengkap, alasan: [] }) } };
    assert.equal((await bacaKesiapanHostNASDesktop()).tersedia, true, 'Semua kontrol wajib membuka gerbang');
    for (const kontrol of Object.keys(kemampuanLengkap) as Array<keyof typeof kemampuanLengkap>) {
      lingkungan.window = { nusantaraNative: { versiApi: 1, nas: fungsiNAS, status: async () => ({ tersedia: false, api: 1, kemampuan: { ...kemampuanLengkap, [kontrol]: false }, alasan: ['Kontrol gagal'] }) } };
      const hasil = await bacaKesiapanHostNASDesktop();
      assert.equal(hasil.tersedia, false, kontrol + ' yang gagal harus mengunci operasi');
      assert.ok(hasil.alasan.length > 0);
    }
    lingkungan.window = { nusantaraNative: { versiApi: 1, nas: fungsiNAS, status: async () => ({ tersedia: true, api: 2, kemampuan: kemampuanLengkap, alasan: [] }) } };
    assert.equal((await bacaKesiapanHostNASDesktop()).tersedia, false, 'Versi API yang tidak cocok ditolak');
    lingkungan.window = { nusantaraNative: { versiApi: 1, nas: fungsiNAS, status: async () => ({ tersedia: true, api: 1, kemampuan: null, alasan: [] }) } };
    assert.equal((await bacaKesiapanHostNASDesktop()).tersedia, false, 'Metadata kemampuan yang hilang ditolak');
    lingkungan.window = { nusantaraNative: { versiApi: 1, nas: fungsiNAS, status: async () => { throw new Error('gagal'); } } };
    assert.equal((await bacaKesiapanHostNASDesktop()).tersedia, false, 'Kegagalan pemeriksaan ditolak');
    console.log('Fase 400 — gerbang kesiapan operasi NAS: LULUS (24 pemeriksaan).');
  } finally {
    if (lama === undefined) Reflect.deleteProperty(lingkungan, 'window'); else lingkungan.window = lama;
  }
}
void utama();
