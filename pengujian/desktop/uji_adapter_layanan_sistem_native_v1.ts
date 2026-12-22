import assert from 'node:assert/strict';
import { buatAdapterLayananSistemNativeV1 } from '../../src/desktop/settings/adapter-layanan-sistem-native';

const ctx = { idPermintaan: 'uji-001', idSesi: 'sesi-uji' };
let daftarDipanggil = 0;
const host = {
  versiApi: 1,
  layananSistem: {
    versiKontrak: 1,
    jaringan: {
      async kapabilitas() { return { tersedia: true, versiKontrak: 1, operasi: ['daftarPerangkat'] }; },
      async daftarPerangkat() {
        daftarDipanggil++;
        return { berhasil: true, data: [{ id: 'wifi0', jenis: 'wifi', tersedia: true, aktif: true, terhubung: false }], idPermintaan: ctx.idPermintaan };
      },
      async bacaKonfigurasi() { return { berhasil: false, kode: 'TIDAK_DIDUKUNG', pesan: 'Belum tersedia', idPermintaan: ctx.idPermintaan }; },
      async aturRadio() { return { berhasil: true, data: {}, idPermintaan: ctx.idPermintaan }; },
      async aturKonfigurasi() { return { berhasil: true, data: {}, idPermintaan: ctx.idPermintaan }; },
    },
  },
};
const adapter = buatAdapterLayananSistemNativeV1(host);
assert.ok(adapter);
assert.equal(adapter.versiKontrak, 1);
assert.ok(adapter.layanan.jaringan);
assert.deepEqual(await adapter.layanan.jaringan.kapabilitas(), { tersedia: true, versiKontrak: 1, operasi: ['daftarPerangkat'] });
const daftar = await adapter.layanan.jaringan.daftarPerangkat(ctx);
assert.equal(daftar.berhasil, true);
assert.equal(daftarDipanggil, 1);
const tidakDidukung = await adapter.layanan.jaringan.bacaKonfigurasi('wifi0', ctx);
assert.equal(tidakDidukung.berhasil, false);
if (!tidakDidukung.berhasil) assert.equal(tidakDidukung.kode, 'TIDAK_DIDUKUNG');

const responsRusak = buatAdapterLayananSistemNativeV1({
  versiApi: 1,
  layananSistem: { versiKontrak: 1, perangkat: {
    async kapabilitas() { return { tersedia: true, versiKontrak: 1, operasi: [] }; },
    async inventaris() { return { berhasil: 'ya', data: [], idPermintaan: 'x' }; },
  } },
});
assert.ok(responsRusak?.layanan.perangkat);
const gagal = await responsRusak.layanan.perangkat.inventaris(ctx);
assert.equal(gagal.berhasil, false);
if (!gagal.berhasil) assert.equal(gagal.kode, 'GAGAL');

assert.equal(buatAdapterLayananSistemNativeV1(undefined), undefined);
assert.equal(buatAdapterLayananSistemNativeV1({ versiApi: 2, layananSistem: { versiKontrak: 1 } }), undefined);
assert.equal(buatAdapterLayananSistemNativeV1({ versiApi: 1, layananSistem: { versiKontrak: 2 } }), undefined);
assert.equal(buatAdapterLayananSistemNativeV1({ versiApi: 1, layananSistem: { versiKontrak: 1, jaringan: {} } }), undefined);
console.log('Adapter layanan sistem native NUSANTARA v1: LULUS (12 pemeriksaan).');
