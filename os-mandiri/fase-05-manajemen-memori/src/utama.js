import fs from 'node:fs';
import { buatPengelolaMemori, validasiPetaMemori, validasiPemetaanVirtual } from './memori.js';
const konfigurasi = JSON.parse(fs.readFileSync(new URL('../konfigurasi/memori.json', import.meta.url), 'utf8'));
const petaContoh = [
  { dasar: 0, ukuran: 0x100000, jenis: 'cadangan' },
  { dasar: 0x100000, ukuran: 0x700000, jenis: 'tersedia' },
  { dasar: 0x800000, ukuran: 0x100000, jenis: 'kernel' }
];
const peta = validasiPetaMemori(petaContoh, konfigurasi.ukuranHalaman);
const pengelola = buatPengelolaMemori(petaContoh, konfigurasi.ukuranHalaman);
const contohAlokasi = pengelola.alokasikan(2);
const pemetaan = validasiPemetaanVirtual([{ virtual: 0xffff800000000000, fisik: 0x100000, ukuran: 0x2000, izin: ['baca'] }], konfigurasi.ukuranHalaman);
const berhasil = peta.valid && pemetaan.valid && contohAlokasi.berhasil;
console.log(JSON.stringify({
  produk: konfigurasi.produk, fase: konfigurasi.fase,
  status: berhasil ? 'VALID' : 'TIDAK_VALID',
  ukuranHalaman: konfigurasi.ukuranHalaman,
  contohAlokasi, statistik: pengelola.statistik(), pemetaanVirtual: pemetaan,
  model: 'simulasi pengelolaan bingkai; belum mengakses RAM perangkat keras'
}, null, 2));
if (!berhasil) process.exitCode = 1;
