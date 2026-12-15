import fs from 'node:fs';
import { validasiKonfigurasiX86, validasiKonfigurasiArm, buatPengendaliInterupsi } from './interupsi.js';

const konfigurasi = JSON.parse(fs.readFileSync(new URL('../konfigurasi/interupsi.json', import.meta.url), 'utf8'));
const x86 = [
  { vektor: 0, jenis: 'pengecualian', handler: 'bagi-nol', tingkatTujuan: 'ring0', prioritas: 10, memilikiKodeKesalahan: false, aktif: true, bolehBersarang: false },
  { vektor: 14, jenis: 'pengecualian', handler: 'kesalahan-halaman', tingkatTujuan: 'ring0', prioritas: 5, memilikiKodeKesalahan: true, aktif: true, bolehBersarang: false },
  { vektor: 32, jenis: 'interupsi-eksternal', handler: 'jam-sistem', tingkatTujuan: 'ring0', prioritas: 100, memilikiKodeKesalahan: false, aktif: true, bolehBersarang: true, sumber: 'pengendali-jam', wajibEoi: true }
];
const arm = [
  { kelas: 'irq', tingkatAsal: 'el0', tingkatTujuan: 'el1', handler: 'irq-dari-el0', prioritas: 100, aktif: true },
  { kelas: 'sinkron', tingkatAsal: 'el0', tingkatTujuan: 'el1', handler: 'sinkron-dari-el0', prioritas: 10, aktif: true }
];
const hasilX86 = validasiKonfigurasiX86(x86, konfigurasi.x86_64.jumlahVektor);
const hasilArm = validasiKonfigurasiArm(arm);
const pengendali = buatPengendaliInterupsi({ maksimumKedalaman: konfigurasi.kebijakan.maksimumKedalamanBersarang });
pengendali.aktifkan();
const contoh = pengendali.mulai(x86[2]);
const status = hasilX86.valid && hasilArm.valid && contoh.valid;
console.log(JSON.stringify({
  produk: konfigurasi.produk, fase: konfigurasi.fase,
  status: status ? 'VALID' : 'TIDAK_VALID',
  x86_64: hasilX86, aarch64: hasilArm,
  contohPenanganan: contoh, statusPengendali: pengendali.status(),
  batas: 'kontrak dan simulasi; belum memasang IDT/vector table hardware atau menjalankan ISR'
}, null, 2));
if (!status) process.exitCode = 1;
