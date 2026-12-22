import assert from 'node:assert/strict';
import { buatHostPaketNAS } from '../../src/host/paket/host-paket-nas';
import type { MesinPaketHostNAS } from '../../src/paket/nas-host-service';

const catatan: string[] = [];
let dipilih = false;
const mesin: MesinPaketHostNAS = {
  async pilihPaketNAS() { dipilih = true; return '/host/staging/demo.nas'; },
  async periksaPaketNAS() {
    return {
      idAplikasi: 'demo', nama: 'Demo', versi: '1.0.0', penerbit: 'penerbit-uji',
      ditandatangani: true, penerbitTepercaya: true, targetKompatibel: true,
      ukuranByte: 1024, izin: ['berkas-baca'], dapatDipasang: true, alasan: [],
    };
  },
  async pasangPaketNAS(_jalur, izin) {
    assert.deepEqual(izin, ['berkas-baca']);
    return { sukses: true, idAplikasi: 'demo', nama: 'Demo', versi: '1.0.0', pesan: 'Terpasang.' };
  },
  async daftarAplikasiNAS() { return [{ id: 'demo', nama: 'Demo', versi: '1.0.0' }]; },
  async hapusPaketNAS() { return { sukses: true, pesan: 'Dihapus.' }; },
};

const host = buatHostPaketNAS({
  pilihBerkasNative: async () => '/host/staging/demo.nas',
  otorisasiAdministrator: async () => true,
  catatAuditPersisten: async entri => { catatan.push(entri.tindakan + ':' + entri.berhasil); },
  direktoriAplikasi: '/host/apps',
  lokasiTrustStore: '/host/trust/nas.json',
  targetHost: 'pc-x86_64',
  mesinUji: mesin,
  periksaLingkunganNative: async () => ({
    direktoriTerlindungi: true, trustStoreTerlindungi: true, auditPersisten: true,
  }),
});
assert.equal(host.versiApi, 1);
const status = await host.status();
assert.equal(status.tersedia, false, 'Host tidak boleh menyatakan siap tanpa transaksi NAS yang terbukti.');
assert.equal(status.kemampuan.auditPersisten, true);
for (const k of ['verifikasiDependensi','jurnalTransaksi','pemulihanOtomatis','isolasiPaket','validasiDependensiSaatCommit'] as const) {
  assert.equal(status.kemampuan[k], false, k + ' harus dinyatakan belum tersedia secara eksplisit.');
}
assert.ok(status.alasan.some(item => item.includes('commit atomik')));
const preview = await host.nas.pratinjauPemasangan() as { idPratinjau: string; idAplikasi: string };
assert.equal(dipilih, true);
assert.equal(preview.idAplikasi, 'demo');
const installed = await host.nas.pasang({ idPratinjau: preview.idPratinjau, izinDisetujui: ['berkas-baca'] }) as { berhasil: boolean };
assert.equal(installed.berhasil, true);
assert.deepEqual(catatan, ['pratinjau:true', 'pasang:true']);
console.log('Fase 342: bootstrap host NAS — 9 pemeriksaan integrasi lulus.');
