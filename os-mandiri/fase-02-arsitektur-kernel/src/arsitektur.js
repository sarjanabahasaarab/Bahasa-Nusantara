import fs from 'node:fs';

const ARSITEKTUR_DIDUKUNG = new Set(['x86_64', 'aarch64']);
const LAPISAN_WAJIB = ['arsitektur', 'boot', 'cpu', 'memori', 'interupsi', 'penjadwal', 'perangkat', 'sistem-berkas', 'layanan'];
const TAHAP_BOOT_WAJIB = ['masuk-boot', 'validasi-informasi-perangkat', 'inisialisasi-konsol', 'inisialisasi-memori', 'serah-terima-kernel'];

export function validasiArsitektur(data) {
  const masalah = [];
  if (!data || typeof data !== 'object' || Array.isArray(data)) return { valid: false, masalah: ['Arsitektur harus berupa objek JSON.'] };
  if (data.produk !== 'NUSANTARA OS') masalah.push('Nama produk harus NUSANTARA OS.');
  if (data.fase !== 2) masalah.push('Nomor fase harus 2.');
  if (data.modelKernel !== 'monolitik-modular') masalah.push('Model kernel harus monolitik-modular pada rancangan awal.');
  if (data.basisKernel !== 'mandiri' || data.kernelInduk !== null) masalah.push('Kernel wajib mandiri dan tidak boleh memiliki kernel induk.');
  if (!Array.isArray(data.arsitekturTarget) || data.arsitekturTarget.length === 0 || data.arsitekturTarget.some(a => !ARSITEKTUR_DIDUKUNG.has(a)) || new Set(data.arsitekturTarget).size !== data.arsitekturTarget.length) masalah.push('Target arsitektur harus berupa daftar unik x86_64 dan/atau aarch64.');
  for (const lapisan of LAPISAN_WAJIB) if (!Array.isArray(data.lapisan) || !data.lapisan.includes(lapisan)) masalah.push(`Lapisan kernel wajib tidak ditemukan: ${lapisan}.`);
  const tahap = data.kontrakBoot?.tahap;
  if (!Array.isArray(tahap) || TAHAP_BOOT_WAJIB.some((t, i) => tahap[i] !== t) || tahap.length !== TAHAP_BOOT_WAJIB.length) masalah.push('Urutan kontrak boot tidak lengkap atau tidak sesuai.');
  if (data.kontrakBoot?.formatInformasi !== 'struktur-terdefinisi') masalah.push('Informasi boot harus menggunakan struktur terdefinisi.');
  if (data.kontrakBoot?.alamatMasuk !== 'simbol-kernel-entry') masalah.push('Titik masuk kernel harus didefinisikan sebagai simbol kernel-entry.');
  if (data.aturan?.bahasaUtama !== 'id-ID') masalah.push('Bahasa utama sistem harus id-ID.');
  if (data.aturan?.dependensiKernelInduk !== false) masalah.push('Kernel tidak boleh bergantung pada kernel induk.');
  if (data.aturan?.isolasiRuangPengguna !== true) masalah.push('Isolasi ruang pengguna wajib direncanakan.');
  if (data.aturan?.driverDiLuarKernelDiutamakan !== true) masalah.push('Driver di luar kernel harus diutamakan bila memungkinkan.');
  if (data.aturan?.perangkatKerasNyataWajibDiujiSebelumKlaimDukungan !== true) masalah.push('Dukungan perangkat keras tidak boleh diklaim tanpa pengujian nyata.');
  for (const arsitektur of data.arsitekturTarget ?? []) {
    const mode = data.modeEksekusi?.[arsitektur];
    if (!mode || !Array.isArray(mode.tingkatPrivilegi) || mode.tingkatPrivilegi.length < 2) masalah.push(`Kontrak mode CPU atau tingkat privilegi belum lengkap: ${arsitektur}.`);
  }
  return { valid: masalah.length === 0, masalah };
}

export function buatRingkasanArsitektur(data) {
  const hasil = validasiArsitektur(data);
  return { produk: 'NUSANTARA OS', fase: 2, status: hasil.valid ? 'VALID' : 'TIDAK_VALID', modelKernel: hasil.valid ? data.modelKernel : null, target: hasil.valid ? [...data.arsitekturTarget] : [], lapisan: hasil.valid ? [...data.lapisan] : [], masalah: hasil.masalah };
}

export function muatArsitektur(lokasi) {
  let data;
  try { data = JSON.parse(fs.readFileSync(lokasi, 'utf8')); }
  catch (galat) { throw new Error(`Gagal membaca spesifikasi arsitektur: ${galat.message}`); }
  const hasil = validasiArsitektur(data);
  if (!hasil.valid) throw new Error(`Spesifikasi arsitektur ditolak: ${hasil.masalah.join(' ')}`);
  return data;
}
