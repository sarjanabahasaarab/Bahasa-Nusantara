const KANAL = /^[a-z][a-z0-9.-]{1,47}$/;
const KOMPONEN = new Set(['cpu','memori','interupsi','perangkat','kernel','berkas','layanan']);
const objek = v => v !== null && typeof v === 'object' && !Array.isArray(v);
const hasil = (errors = [], data = {}) => ({ valid: errors.length === 0, errors, ...data });
const salin = v => structuredClone(v);

export function validasiPesan(p) {
  if (!objek(p)) return hasil(['Pesan antarbagian harus berupa objek.']);
  const e = [];
  if (typeof p.dari !== 'string' || !KOMPONEN.has(p.dari)) e.push('Pengirim tidak dikenal.');
  if (typeof p.ke !== 'string' || !KOMPONEN.has(p.ke)) e.push('Penerima tidak dikenal.');
  if (typeof p.kanal !== 'string' || !KANAL.test(p.kanal)) e.push('Nama kanal tidak sah.');
  if (typeof p.jenis !== 'string' || !/^[A-Z][A-Z0-9_]{1,47}$/.test(p.jenis)) e.push('Jenis pesan tidak sah.');
  if (p.korelasiId !== undefined && (typeof p.korelasiId !== 'string' || p.korelasiId.length > 96)) e.push('ID korelasi tidak sah.');
  if (p.muatan !== undefined && !objek(p.muatan)) e.push('Muatan pesan harus berupa objek.');
  return hasil(e);
}

export function buatBusPesan({ kapasitasAntrean = 128, pencatatLog = null } = {}) {
  if (!Number.isInteger(kapasitasAntrean) || kapasitasAntrean < 1 || kapasitasAntrean > 100000) throw new RangeError('Kapasitas antrean harus 1–100000.');
  const pelanggan = new Map(); let nomor = 0, terkirim = 0, ditolak = 0, terbuang = 0;
  function catat(tingkat, kodeEvent, pesan) { if (pencatatLog) pencatatLog.catat({ tingkat, komponen: 'kernel', kodeEvent, pesan }); }
  return {
    berlangganan(kanal, komponen, { kapasitas = kapasitasAntrean } = {}) {
      if (typeof kanal !== 'string' || !KANAL.test(kanal) || !KOMPONEN.has(komponen)) throw new TypeError('Kanal atau komponen tidak sah.');
      if (!Number.isInteger(kapasitas) || kapasitas < 1 || kapasitas > 100000) throw new RangeError('Kapasitas pelanggan tidak sah.');
      const id = `pelanggan-${++nomor}`; pelanggan.set(id, { id, kanal, komponen, kapasitas, antrean: [], aktif: true });
      return id;
    },
    berhenti(id) { const p = pelanggan.get(id); if (!p) return hasil(['Pelanggan tidak ditemukan.']); pelanggan.delete(id); return hasil([], { dihentikan: id }); },
    kirim(input, waktu = new Date().toISOString()) {
      const v = validasiPesan(input); if (!v.valid) { ditolak++; return v; }
      if (typeof waktu !== 'string' || Number.isNaN(Date.parse(waktu))) { ditolak++; return hasil(['Waktu pesan tidak valid.']); }
      const pesan = Object.freeze({ id: `pesan-${++nomor}`, ...salin(input), waktu }); let jumlah = 0;
      for (const p of pelanggan.values()) if (p.aktif && p.kanal === input.kanal && (p.komponen === input.ke || p.komponen === input.dari)) {
        if (p.antrean.length >= p.kapasitas) { p.antrean.shift(); terbuang++; }
        p.antrean.push(pesan); jumlah++;
      }
      terkirim++; catat('DEBUG', 'IPC_PESAN_TERKIRIM', `Pesan ${pesan.id} dikirim pada kanal ${input.kanal}.`);
      return hasil([], { pesan: salin(pesan), pelangganTerjangkau: jumlah });
    },
    terima(id) { const p = pelanggan.get(id); if (!p) return hasil(['Pelanggan tidak ditemukan.']); const pesan = p.antrean.shift() ?? null; return hasil([], { pesan: pesan ? salin(pesan) : null }); },
    statistik() { return { pelanggan: pelanggan.size, terkirim, ditolak, terbuang, antrean: [...pelanggan.values()].reduce((n,p) => n+p.antrean.length,0) }; },
    daftarPelanggan() { return [...pelanggan.values()].map(({id,kanal,komponen,kapasitas,antrean}) => ({id,kanal,komponen,kapasitas,menunggu:antrean.length})); }
  };
}

export function buatMutex() {
  let pemilik = null; const tunggu = []; let nomor = 0;
  return {
    kunci(pemilikBaru) {
      if (typeof pemilikBaru !== 'string' || !pemilikBaru.trim()) return hasil(['Identitas pemilik wajib diisi.']);
      if (pemilik === null) { pemilik = pemilikBaru; return hasil([], { diperoleh: true, pemilik }); }
      if (pemilik === pemilikBaru) return hasil(['Mutex tidak dapat dikunci ulang oleh pemilik yang sama.'], { diperoleh: false });
      if (tunggu.some(x => x.pemilik === pemilikBaru)) return hasil(['Pemilik sudah berada dalam antrean.'], { diperoleh: false });
      const tiket = `tiket-${++nomor}`; tunggu.push({ pemilik: pemilikBaru, tiket }); return hasil([], { diperoleh: false, menunggu: true, tiket });
    },
    buka(pemilikSaatIni) {
      if (pemilik !== pemilikSaatIni) return hasil(['Hanya pemilik mutex yang boleh membukanya.']);
      const sebelumnya = pemilik, berikut = tunggu.shift() ?? null; pemilik = berikut?.pemilik ?? null;
      return hasil([], { dibuka: sebelumnya, diserahkanKe: pemilik, tiket: berikut?.tiket ?? null });
    },
    status() { return { terkunci: pemilik !== null, pemilik, jumlahMenunggu: tunggu.length, antrean: tunggu.map(x => ({...x})) }; }
  };
}

export function buatSemaphore({ jumlahAwal = 1, maksimum = jumlahAwal } = {}) {
  if (!Number.isInteger(jumlahAwal) || !Number.isInteger(maksimum) || jumlahAwal < 0 || maksimum < 1 || jumlahAwal > maksimum) throw new RangeError('Nilai semaphore tidak sah.');
  let tersedia = jumlahAwal; const pemegang = new Set();
  return {
    ambil(id) { if (typeof id !== 'string' || !id.trim()) return hasil(['Identitas peminta wajib diisi.']); if (pemegang.has(id)) return hasil(['Peminta sudah memegang semaphore.']); if (tersedia === 0) return hasil([], { diperoleh: false }); tersedia--; pemegang.add(id); return hasil([], { diperoleh: true, tersedia }); },
    lepas(id) { if (!pemegang.has(id)) return hasil(['Semaphore tidak dipegang oleh peminta ini.']); pemegang.delete(id); tersedia++; return hasil([], { dilepas: true, tersedia }); },
    status() { return { tersedia, maksimum, jumlahPemegang: pemegang.size, pemegang: [...pemegang] }; }
  };
}

export function buatPenghalang(jumlahPeserta) {
  if (!Number.isInteger(jumlahPeserta) || jumlahPeserta < 1 || jumlahPeserta > 10000) throw new RangeError('Jumlah peserta harus 1–10000.');
  let generasi = 0; const peserta = new Set();
  return {
    tiba(id) { if (typeof id !== 'string' || !id.trim()) return hasil(['Identitas peserta wajib diisi.']); if (peserta.has(id)) return hasil(['Peserta sudah tiba pada generasi ini.']); peserta.add(id);
      if (peserta.size === jumlahPeserta) { const selesai = generasi++; peserta.clear(); return hasil([], { terbuka: true, generasi: selesai }); }
      return hasil([], { terbuka: false, menunggu: jumlahPeserta-peserta.size, generasi });
    },
    status() { return { generasi, tiba: peserta.size, dibutuhkan: jumlahPeserta }; }
  };
}

export function buatPengelolaSumberDaya() {
  const mutex = new Map();
  return {
    daftar(nama) { if (typeof nama !== 'string' || !/^[a-z][a-z0-9.-]{1,47}$/.test(nama)) return hasil(['Nama sumber daya tidak sah.']); if (mutex.has(nama)) return hasil(['Sumber daya sudah terdaftar.']); mutex.set(nama, buatMutex()); return hasil([], { terdaftar: nama }); },
    kunci(nama, pemilik) { const m = mutex.get(nama); return m ? m.kunci(pemilik) : hasil(['Sumber daya tidak ditemukan.']); },
    buka(nama, pemilik) { const m = mutex.get(nama); return m ? m.buka(pemilik) : hasil(['Sumber daya tidak ditemukan.']); },
    status(nama) { const m = mutex.get(nama); return m ? hasil([], { status: m.status() }) : hasil(['Sumber daya tidak ditemukan.']); },
    semua() { return [...mutex.keys()].map(nama => ({ nama, ...mutex.get(nama).status() })); }
  };
}
