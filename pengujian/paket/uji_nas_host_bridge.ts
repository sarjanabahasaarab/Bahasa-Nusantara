import assert from 'node:assert/strict';
import { periksaAdapterHostNAS } from '../../src/paket/nas-host-bridge';

const kosong = periksaAdapterHostNAS(undefined);
assert.equal(kosong.tersedia, false);
assert.match(kosong.alasan, /belum menyediakan/i);

const versiSalah = periksaAdapterHostNAS({
  versiKontrak: 2,
  platform: 'pengembangan',
  bacaKatalog: async () => ({}),
  bacaAplikasiTerpasang: async () => ({}),
  periksaKesehatan: async () => ({}),
  bacaRiwayatVersi: async () => ({}),
});
assert.equal(versiSalah.tersedia, false);

const androidX86 = periksaAdapterHostNAS({
  versiKontrak: 1,
  platform: 'mobile-x86_64',
  bacaKatalog: async () => ({}),
  bacaAplikasiTerpasang: async () => ({}),
  periksaKesehatan: async () => ({}),
  bacaRiwayatVersi: async () => ({}),
});
assert.equal(androidX86.tersedia, true);

const operasiKurang = periksaAdapterHostNAS({
  versiKontrak: 1,
  platform: 'pengembangan',
  bacaKatalog: async () => ({}),
});
assert.equal(operasiKurang.tersedia, false);

const valid = periksaAdapterHostNAS({
  versiKontrak: 1,
  platform: 'pengembangan',
  bacaKatalog: async () => ({}),
  bacaAplikasiTerpasang: async () => ({}),
  periksaKesehatan: async () => ({}),
  bacaRiwayatVersi: async () => ({}),
});
assert.equal(valid.tersedia, true);
assert.equal(valid.alasan, 'Adapter host NAS tersedia.');

const getterRusak = Object.defineProperty({}, 'versiKontrak', {
  get() { throw new Error('detail internal host'); },
});
const hasilGetterRusak = periksaAdapterHostNAS(getterRusak);
assert.equal(hasilGetterRusak.tersedia, false);
assert.match(hasilGetterRusak.alasan, /gagal diperiksa/i);
assert.doesNotMatch(hasilGetterRusak.alasan, /detail internal host/);

const proxyRusak = new Proxy({}, {
  get() { throw new Error('proxy host error'); },
});
const hasilProxyRusak = periksaAdapterHostNAS(proxyRusak);
assert.equal(hasilProxyRusak.tersedia, false);
assert.match(hasilProxyRusak.alasan, /gagal diperiksa/i);

const platformTidakDikenal = periksaAdapterHostNAS({
  versiKontrak: 1,
  platform: 'platform-asing',
  bacaKatalog: async () => ({}),
  bacaAplikasiTerpasang: async () => ({}),
  periksaKesehatan: async () => ({}),
  bacaRiwayatVersi: async () => ({}),
});
assert.equal(platformTidakDikenal.tersedia, false);

console.log('NAS host bridge: 8 pemeriksaan lulus.');
