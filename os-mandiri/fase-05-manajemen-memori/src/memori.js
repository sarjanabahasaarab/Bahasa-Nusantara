const JENIS_WILAYAH = new Set(['tersedia', 'kernel', 'bootloader', 'perangkat', 'acpi', 'cadangan']);
const IZIN = new Set(['baca', 'tulis', 'eksekusi']);

function bilanganAlamat(n) {
  return Number.isSafeInteger(n) && n >= 0;
}

export function validasiPetaMemori(peta, ukuranHalaman = 4096) {
  const masalah = [];
  if (!Array.isArray(peta) || peta.length === 0) return { valid: false, masalah: ['Peta memori wajib berupa daftar yang tidak kosong.'] };
  if (!Number.isSafeInteger(ukuranHalaman) || ukuranHalaman <= 0) return { valid: false, masalah: ['Ukuran halaman tidak valid.'] };
  const urut = [...peta].sort((a, b) => a.dasar - b.dasar);
  for (let i = 0; i < urut.length; i++) {
    const w = urut[i];
    if (!w || !bilanganAlamat(w.dasar) || !Number.isSafeInteger(w.ukuran) || w.ukuran <= 0) {
      masalah.push('Dasar dan ukuran setiap wilayah harus berupa bilangan alamat yang valid.');
      continue;
    }
    if (!JENIS_WILAYAH.has(w.jenis)) masalah.push('Jenis wilayah memori tidak dikenal.');
    if (!Number.isSafeInteger(w.dasar + w.ukuran)) masalah.push('Rentang wilayah melampaui batas bilangan aman.');
    if (i > 0) {
      const sebelumnya = urut[i - 1];
      if (bilanganAlamat(sebelumnya.dasar) && Number.isSafeInteger(sebelumnya.ukuran) &&
          w.dasar < sebelumnya.dasar + sebelumnya.ukuran) masalah.push('Wilayah memori saling tumpang tindih.');
    }
  }
  return { valid: masalah.length === 0, masalah };
}

export function buatPengelolaMemori(peta, ukuranHalaman = 4096) {
  const pemeriksaan = validasiPetaMemori(peta, ukuranHalaman);
  if (!pemeriksaan.valid) throw new Error(pemeriksaan.masalah.join(' '));
  const bebas = [];
  for (const wilayah of peta.filter(w => w.jenis === 'tersedia')) {
    const awal = Math.ceil(wilayah.dasar / ukuranHalaman);
    const akhir = Math.floor((wilayah.dasar + wilayah.ukuran) / ukuranHalaman);
    for (let nomor = awal; nomor < akhir; nomor++) bebas.push(nomor);
  }
  const tersedia = new Set(bebas);
  const terpakai = new Set();
  return {
    ukuranHalaman,
    statistik() {
      return { halamanTersedia: tersedia.size + terpakai.size, halamanBebas: tersedia.size, halamanTerpakai: terpakai.size };
    },
    alokasikan(jumlah = 1) {
      if (!Number.isSafeInteger(jumlah) || jumlah <= 0) return { berhasil: false, alasan: 'Jumlah halaman harus bilangan bulat positif.' };
      const kandidat = [...tersedia].sort((a, b) => a - b);
      let rentang = [];
      for (const nomor of kandidat) {
        if (rentang.length === 0 || nomor === rentang[rentang.length - 1] + 1) rentang.push(nomor);
        else rentang = [nomor];
        if (rentang.length === jumlah) {
          for (const n of rentang) { tersedia.delete(n); terpakai.add(n); }
          return { berhasil: true, alamatDasar: rentang[0] * ukuranHalaman, jumlahHalaman: jumlah };
        }
      }
      return { berhasil: false, alasan: 'Tidak tersedia rentang halaman fisik yang cukup dan berurutan.' };
    },
    lepaskan(alamatDasar, jumlah = 1) {
      if (!Number.isSafeInteger(alamatDasar) || alamatDasar < 0 || alamatDasar % ukuranHalaman !== 0 ||
          !Number.isSafeInteger(jumlah) || jumlah <= 0) return { berhasil: false, alasan: 'Alamat atau jumlah halaman tidak valid.' };
      const awal = alamatDasar / ukuranHalaman;
      for (let i = 0; i < jumlah; i++) if (!terpakai.has(awal + i)) {
        return { berhasil: false, alasan: 'Halaman belum dialokasikan atau rentang pelepasan tidak dimiliki.' };
      }
      for (let i = 0; i < jumlah; i++) { terpakai.delete(awal + i); tersedia.add(awal + i); }
      return { berhasil: true };
    }
  };
}

export function validasiPemetaanVirtual(pemetaan, ukuranHalaman = 4096) {
  const masalah = [];
  if (!Array.isArray(pemetaan)) return { valid: false, masalah: ['Pemetaan virtual harus berupa daftar.'] };
  const virtual = [];
  const fisik = [];
  for (const m of pemetaan) {
    if (!m || !bilanganAlamat(m.virtual) || !bilanganAlamat(m.fisik) ||
        !Number.isSafeInteger(m.ukuran) || m.ukuran <= 0) {
      masalah.push('Alamat virtual, fisik, dan ukuran pemetaan tidak valid.');
      continue;
    }
    if (m.virtual % ukuranHalaman || m.fisik % ukuranHalaman || m.ukuran % ukuranHalaman) masalah.push('Pemetaan harus selaras dengan ukuran halaman.');
    if (!Array.isArray(m.izin) || m.izin.length === 0 || m.izin.some(i => !IZIN.has(i)) || new Set(m.izin).size !== m.izin.length) masalah.push('Daftar izin pemetaan tidak valid.');
    if (m.izin?.includes('tulis') && m.izin?.includes('eksekusi')) masalah.push('Pemetaan W+X dilarang.');
    virtual.push([m.virtual, m.virtual + m.ukuran]);
    fisik.push([m.fisik, m.fisik + m.ukuran]);
  }
  for (const rentang of [virtual, fisik]) {
    rentang.sort((a, b) => a[0] - b[0]);
    for (let i = 1; i < rentang.length; i++) if (rentang[i][0] < rentang[i - 1][1]) masalah.push('Rentang pemetaan saling tumpang tindih.');
  }
  return { valid: masalah.length === 0, masalah };
}
