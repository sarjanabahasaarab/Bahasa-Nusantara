import fs from 'node:fs';
import { validasiKonfigurasiCPU } from './cpu.js';

const lokasi = new URL('../konfigurasi/arsitektur-cpu.json', import.meta.url);
const konfigurasi = JSON.parse(fs.readFileSync(lokasi, 'utf8'));
const hasil = validasiKonfigurasiCPU(konfigurasi);
console.log(JSON.stringify({
  produk: konfigurasi.produk,
  fase: konfigurasi.fase,
  status: hasil.valid ? 'VALID' : 'TIDAK_VALID',
  arsitektur: hasil.valid ? konfigurasi.arsitekturDidukung : [],
  model: 'konteks CPU tervalidasi; belum menjalankan instruksi perangkat keras',
  masalah: hasil.masalah
}, null, 2));
if (!hasil.valid) process.exitCode = 1;
