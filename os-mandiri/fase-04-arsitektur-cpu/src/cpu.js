const ARSITEKTUR = new Set(['x86_64', 'aarch64']);

export function validasiKonfigurasiCPU(konfigurasi) {
  const masalah = [];
  if (!konfigurasi || typeof konfigurasi !== 'object' || Array.isArray(konfigurasi)) {
    return { valid: false, masalah: ['Konfigurasi CPU harus berupa objek.'] };
  }
  if (konfigurasi.produk !== 'NUSANTARA OS' || konfigurasi.fase !== 4) masalah.push('Identitas produk atau fase tidak sesuai.');
  if (konfigurasi.versi !== '0.1.0' || konfigurasi.bahasa !== 'id-ID') masalah.push('Versi atau bahasa konfigurasi tidak sesuai.');
  if (!Array.isArray(konfigurasi.arsitekturDidukung) || konfigurasi.arsitekturDidukung.length === 0 ||
      konfigurasi.arsitekturDidukung.some(a => !ARSITEKTUR.has(a)) ||
      new Set(konfigurasi.arsitekturDidukung).size !== konfigurasi.arsitekturDidukung.length) {
    masalah.push('Daftar arsitektur CPU tidak valid.');
  }
  if (konfigurasi.statusImplementasi !== 'spesifikasi-dan-validator') masalah.push('Status implementasi harus transparan.');
  const aturan = konfigurasi.aturan;
  if (!aturan || aturan.lebarAlamat !== 64 || aturan.selarasStackByte !== 16 ||
      aturan.selarasEntryByte !== 4 || aturan.interupsiSaatSerahKendali !== 'nonaktif' ||
      aturan.konteksPerCpuTerpisah !== true) masalah.push('Aturan dasar eksekusi CPU tidak lengkap.');
  for (const arsitektur of konfigurasi.arsitekturDidukung ?? []) {
    const tingkat = konfigurasi.tingkatHakAkses?.[arsitektur];
    const register = konfigurasi.register?.[arsitektur];
    if (!tingkat?.kernel || !tingkat?.pengguna) masalah.push(`Tingkat hak akses ${arsitektur} belum lengkap.`);
    if (!Array.isArray(register) || register.length === 0 || new Set(register).size !== register.length) {
      masalah.push(`Daftar register ${arsitektur} tidak valid.`);
    }
  }
  return { valid: masalah.length === 0, masalah };
}

export function validasiKonteksCPU(konteks, konfigurasi) {
  const masalah = [];
  if (!konteks || typeof konteks !== 'object' || Array.isArray(konteks)) {
    return { valid: false, masalah: ['Konteks CPU harus berupa objek.'] };
  }
  if (!konfigurasi.arsitekturDidukung.includes(konteks.arsitektur)) masalah.push('Arsitektur konteks tidak didukung.');
  if (!['kernel', 'pengguna'].includes(konteks.mode)) masalah.push('Mode eksekusi harus kernel atau pengguna.');
  const tingkat = konfigurasi.tingkatHakAkses?.[konteks.arsitektur];
  if (tingkat && konteks.tingkatHakAkses !== tingkat[konteks.mode]) masalah.push('Tingkat hak akses tidak cocok dengan arsitektur dan mode.');
  if (!Number.isSafeInteger(konteks.penunjukInstruksi) || konteks.penunjukInstruksi < 0) masalah.push('Penunjuk instruksi tidak valid.');
  if (!Number.isSafeInteger(konteks.penunjukStack) || konteks.penunjukStack <= 0 ||
      konteks.penunjukStack % konfigurasi.aturan.selarasStackByte !== 0) masalah.push('Penunjuk stack harus positif dan selaras 16 byte.');
  if (!Number.isSafeInteger(konteks.flags) || konteks.flags < 0) masalah.push('Register flags/status harus bilangan bulat aman nonnegatif.');
  if (typeof konteks.interupsiAktif !== 'boolean') masalah.push('Status interupsi harus dinyatakan secara boolean.');
  if (konteks.sedangSerahKendali === true && konteks.interupsiAktif !== false) masalah.push('Interupsi wajib nonaktif saat serah-kendali.');
  if (typeof konteks.idCpu !== 'string' || konteks.idCpu.trim() === '') masalah.push('Identitas CPU logis wajib diisi.');
  if (typeof konteks.register !== 'object' || konteks.register === null || Array.isArray(konteks.register)) masalah.push('Kumpulan register harus berupa objek.');
  else {
    const wajib = konfigurasi.register?.[konteks.arsitektur] ?? [];
    for (const nama of wajib) if (!(nama in konteks.register)) masalah.push(`Register wajib hilang: ${nama}.`);
  }
  if (konteks.peristiwa && !['interupsi', 'pengecualian', 'pemanggilan-sistem'].includes(konteks.peristiwa.jenis)) {
    masalah.push('Jenis peristiwa CPU tidak dikenal.');
  }
  return { valid: masalah.length === 0, masalah };
}

export function buatKonteksCPU({ arsitektur, mode, idCpu, penunjukInstruksi, penunjukStack, flags = 0, register = {}, konfigurasi }) {
  const tingkat = konfigurasi.tingkatHakAkses?.[arsitektur];
  const konteks = {
    arsitektur, mode, idCpu, penunjukInstruksi, penunjukStack, flags,
    tingkatHakAkses: tingkat?.[mode], register: { ...register },
    interupsiAktif: false, sedangSerahKendali: true
  };
  const hasil = validasiKonteksCPU(konteks, konfigurasi);
  return { ...konteks, valid: hasil.valid, masalah: hasil.masalah };
}
