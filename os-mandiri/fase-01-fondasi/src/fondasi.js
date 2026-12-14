import fs from 'node:fs';
import path from 'node:path';

export const IDENTITAS_BAWAAN = Object.freeze({
  nama: 'NUSANTARA OS',
  namaResmi: 'Sistem Operasi NUSANTARA',
  versi: '0.1.0-dev',
  fase: 1,
  arsitekturDidukung: ['x86_64', 'aarch64'],
  bahasaUtama: 'id-ID',
  basisKernel: 'mandiri',
  kernelInduk: null,
});

const wajib = ['nama', 'namaResmi', 'versi', 'fase', 'arsitekturDidukung', 'bahasaUtama', 'basisKernel', 'kernelInduk'];
const versiSemver = /^\\d+\\.\\d+\\.\\d+(?:-[0-9A-Za-z.-]+)?$/;

export function validasiKonfigurasi(konfigurasi) {
  const masalah = [];
  if (!konfigurasi || typeof konfigurasi !== 'object' || Array.isArray(konfigurasi)) {
    return { valid: false, masalah: ['Konfigurasi harus berupa objek.'] };
  }
  for (const kunci of wajib) if (!(kunci in konfigurasi)) masalah.push(`Properti wajib tidak ditemukan: ${kunci}`);
  if (typeof konfigurasi.nama !== 'string' || !konfigurasi.nama.trim()) masalah.push('Nama OS wajib berupa teks yang tidak kosong.');
  if (typeof konfigurasi.namaResmi !== 'string' || !konfigurasi.namaResmi.trim()) masalah.push('Nama resmi OS wajib diisi.');
  if (typeof konfigurasi.versi !== 'string' || !versiSemver.test(konfigurasi.versi)) masalah.push('Versi harus mengikuti pola semver, misalnya 0.1.0-dev.');
  if (konfigurasi.fase !== 1) masalah.push('Konfigurasi ini harus menyatakan fase 1.');
  if (!Array.isArray(konfigurasi.arsitekturDidukung) || konfigurasi.arsitekturDidukung.length === 0 || konfigurasi.arsitekturDidukung.some(a => !['x86_64', 'aarch64'].includes(a))) masalah.push('Arsitektur harus berisi x86_64 dan/atau aarch64.');
  if (konfigurasi.bahasaUtama !== 'id-ID') masalah.push('Bahasa utama NUSANTARA OS harus id-ID.');
  if (konfigurasi.basisKernel !== 'mandiri' || konfigurasi.kernelInduk !== null) masalah.push('Kernel harus didefinisikan mandiri tanpa kernel induk.');
  return { valid: masalah.length === 0, masalah };
}

export function buatLaporanFondasi(konfigurasi = IDENTITAS_BAWAAN) {
  const hasil = validasiKonfigurasi(konfigurasi);
  return Object.freeze({
    produk: 'NUSANTARA OS', fase: 1, status: hasil.valid ? 'VALID' : 'TIDAK_VALID',
    identitas: hasil.valid ? { ...konfigurasi, arsitekturDidukung: [...konfigurasi.arsitekturDidukung] } : null,
    masalah: [...hasil.masalah],
  });
}

export function muatKonfigurasi(lokasiBerkas) {
  const teks = fs.readFileSync(lokasiBerkas, 'utf8');
  let data;
  try { data = JSON.parse(teks); }
  catch (galat) { throw new Error(`Berkas konfigurasi bukan JSON yang sah: ${galat.message}`); }
  const hasil = validasiKonfigurasi(data);
  if (!hasil.valid) throw new Error(`Konfigurasi NUSANTARA OS ditolak: ${hasil.masalah.join('; ')}`);
  return data;
}

export function catatAktivitas(lokasiBerkas, pesan, { waktu = new Date(), tingkat = 'INFO' } = {}) {
  if (typeof pesan !== 'string' || !pesan.trim()) throw new TypeError('Pesan aktivitas tidak boleh kosong.');
  if (!['INFO', 'PERINGATAN', 'GALAT'].includes(tingkat)) throw new TypeError('Tingkat aktivitas tidak dikenal.');
  const tujuan = path.resolve(lokasiBerkas);
  fs.mkdirSync(path.dirname(tujuan), { recursive: true });
  const baris = JSON.stringify({ waktu: waktu.toISOString(), tingkat, pesan: pesan.trim() });
  fs.appendFileSync(tujuan, `${baris}\\n`, { encoding: 'utf8', mode: 0o600 });
  return baris;
}
