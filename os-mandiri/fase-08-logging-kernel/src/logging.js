const TINGKAT = new Set(['DEBUG','INFO','WARNING','ERROR','FATAL']);
const KOMPONEN = new Set(['cpu','memori','interupsi','perangkat','kernel','berkas','layanan']);
const KODE = /^[A-Z][A-Z0-9_]{2,63}$/;
const objek = (v) => v !== null && typeof v === 'object' && !Array.isArray(v);
const hasil = (errors = [], data = {}) => ({ valid: errors.length === 0, errors, ...data });

export function validasiEntri(input) {
  const e = [];
  if (!objek(input)) return hasil(['Entri log harus berupa objek.']);
  if (!TINGKAT.has(input.tingkat)) e.push('Tingkat log tidak dikenal.');
  if (!KOMPONEN.has(input.komponen)) e.push('Komponen log tidak dikenal.');
  if (typeof input.kodeEvent !== 'string' || !KODE.test(input.kodeEvent)) e.push('Kode event tidak sah.');
  if (typeof input.pesan !== 'string' || input.pesan.trim().length < 1 || input.pesan.length > 1024) e.push('Pesan wajib berisi 1–1024 karakter.');
  if (input.cpuId !== undefined && (!Number.isSafeInteger(input.cpuId) || input.cpuId < 0)) e.push('ID CPU harus bilangan bulat aman tidak negatif.');
  if (input.prosesId !== undefined && (!Number.isSafeInteger(input.prosesId) || input.prosesId < 0)) e.push('ID proses harus bilangan bulat aman tidak negatif.');
  if (input.konteks !== undefined && !objek(input.konteks)) e.push('Konteks harus berupa objek.');
  return hasil(e);
}

export function buatEntriLog(input, waktu = new Date().toISOString()) {
  const v = validasiEntri(input);
  if (!v.valid) return hasil(v.errors);
  if (typeof waktu !== 'string' || Number.isNaN(Date.parse(waktu))) return hasil(['Waktu log tidak valid.']);
  return hasil([], { entri: Object.freeze({
    tingkat: input.tingkat, komponen: input.komponen, kodeEvent: input.kodeEvent,
    pesan: input.pesan.trim(), waktu,
    ...(input.cpuId === undefined ? {} : { cpuId: input.cpuId }),
    ...(input.prosesId === undefined ? {} : { prosesId: input.prosesId }),
    ...(input.konteks === undefined ? {} : { konteks: Object.freeze({ ...input.konteks }) })
  }) });
}

export function buatPencatatLog({ kapasitas = 512, tingkatMinimum = 'DEBUG' } = {}) {
  if (!Number.isInteger(kapasitas) || kapasitas < 1 || kapasitas > 100000) throw new RangeError('Kapasitas buffer harus 1–100000.');
  if (!TINGKAT.has(tingkatMinimum)) throw new RangeError('Tingkat minimum tidak dikenal.');
  const urutan = ['DEBUG','INFO','WARNING','ERROR','FATAL'];
  const buffer = []; let terbuang = 0, ditolak = 0;
  return {
    catat(input, waktu) {
      const v = validasiEntri(input); if (!v.valid) { ditolak++; return v; }
      if (urutan.indexOf(input.tingkat) < urutan.indexOf(tingkatMinimum)) return hasil([], { diabaikan: true, alasan: 'Di bawah tingkat minimum.' });
      const r = buatEntriLog(input, waktu); if (!r.valid) { ditolak++; return r; }
      if (buffer.length === kapasitas) { buffer.shift(); terbuang++; }
      buffer.push(r.entri); return hasil([], { entri: r.entri });
    },
    semua() { return buffer.map(x => ({ ...x, ...(x.konteks ? { konteks: { ...x.konteks } } : {}) })); },
    cari(filter = {}) {
      if (!objek(filter)) return [];
      return buffer.filter(x =>
        (filter.tingkat === undefined || x.tingkat === filter.tingkat) &&
        (filter.komponen === undefined || x.komponen === filter.komponen) &&
        (filter.kodeEvent === undefined || x.kodeEvent === filter.kodeEvent) &&
        (filter.cpuId === undefined || x.cpuId === filter.cpuId) &&
        (filter.teks === undefined || (x.pesan + ' ' + x.kodeEvent).toLocaleLowerCase('id-ID').includes(String(filter.teks).toLocaleLowerCase('id-ID')))
      ).map(x => ({ ...x }));
    },
    statistik() {
      return { jumlah: buffer.length, kapasitas, terbuang, ditolak,
        perTingkat: Object.fromEntries(urutan.map(k => [k, buffer.filter(x => x.tingkat === k).length])),
        perKomponen: Object.fromEntries([...KOMPONEN].map(k => [k, buffer.filter(x => x.komponen === k).length])) };
    },
    bersihkan() { const jumlah = buffer.length; buffer.length = 0; return { dibersihkan: jumlah }; }
  };
}

export function buatDiagnostikPerangkat(pencatat) {
  if (!pencatat || typeof pencatat.catat !== 'function') throw new TypeError('Pencatat log wajib tersedia.');
  return {
    catatStatus({ nama, status, pesan, cpuId, konteks = {} }, waktu) {
      if (typeof nama !== 'string' || !nama.trim() || typeof status !== 'string' || !status.trim()) return hasil(['Nama perangkat dan status wajib diisi.']);
      const tingkat = status === 'gagal' ? 'ERROR' : status === 'peringatan' ? 'WARNING' : 'INFO';
      return pencatat.catat({ tingkat, komponen: 'perangkat', kodeEvent: 'PERANGKAT_DIAGNOSTIK',
        pesan: pesan || `Diagnostik perangkat ${nama}: ${status}.`, ...(cpuId === undefined ? {} : { cpuId }),
        konteks: { namaPerangkat: nama, status, ...konteks } }, waktu);
    }
  };
}

// Integrasi eksplisit: penanganan Fase 7 tetap menjadi sumber keputusan panic;
// logger Fase 8 merekam peristiwa sebelum hasil fatal dikembalikan.
export function buatJembatanKesalahan({ penanganKesalahan, pencatatLog }) {
  if (!penanganKesalahan || typeof penanganKesalahan.tangani !== 'function' || !pencatatLog || typeof pencatatLog.catat !== 'function') {
    throw new TypeError('Penangan kesalahan Fase 7 dan pencatat log Fase 8 wajib tersedia.');
  }
  return {
    tangani(input, waktu) {
      const r = penanganKesalahan.tangani(input, waktu);
      if (!r.valid) return r;
      const tingkat = input.tingkat === 'fatal' ? 'FATAL' : input.tingkat === 'kesalahan' ? 'ERROR' : input.tingkat === 'peringatan' ? 'WARNING' : 'INFO';
      const komponen = input.kategori === 'prosesor' ? 'cpu' : (input.kategori === 'memori' || input.kategori === 'interupsi' || input.kategori === 'perangkat' || input.kategori === 'berkas' ? input.kategori : 'kernel');
      const catatan = pencatatLog.catat({ tingkat, komponen, kodeEvent: input.kode, pesan: input.pesan,
        ...(input.cpuId === undefined ? {} : { cpuId: input.cpuId }),
        ...(input.konteks === undefined ? {} : { konteks: input.konteks }) }, waktu);
      if (!catatan.valid) return catatan;
      return hasil([], { ...r, log: catatan.entri, urutan: tingkat === 'FATAL' ? 'log-fatal-tercatat-sebelum-panic-dikembalikan' : 'log-tercatat' });
    }
  };
}
