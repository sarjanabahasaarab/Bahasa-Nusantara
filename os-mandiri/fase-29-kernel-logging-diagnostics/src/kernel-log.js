const TINGKAT = Object.freeze({
  TRACE: 10, DEBUG: 20, INFO: 30, WARN: 40, ERROR: 50, FATAL: 60
});
const hasil = (errors = [], data = {}) => ({ valid: errors.length === 0, errors, ...data });
const objek = value => value !== null && typeof value === 'object' && !Array.isArray(value);
const memiliki = (object, key) => Object.prototype.hasOwnProperty.call(object, key);
function bekukan(value) {
  if (value && typeof value === 'object' && !Object.isFrozen(value)) {
    for (const child of Object.values(value)) bekukan(child);
    Object.freeze(value);
  }
  return value;
}
function salinEvent(event) {
  return { ...event, konteks: normalisasi(event.konteks) };
}

function normalisasi(value, seen = new WeakSet(), depth = 0) {
  if (value === null || value === undefined) return null;
  if (typeof value === 'string') return value.slice(0, 4096);
  if (typeof value === 'boolean') return value;
  if (typeof value === 'number') return Number.isFinite(value) ? value : String(value);
  if (typeof value === 'bigint') return '0x' + value.toString(16);
  if (typeof value === 'function') return '[fungsi]';
  if (typeof value !== 'object') return String(value);
  if (depth >= 8) return '[batas-kedalaman]';
  if (seen.has(value)) return '[referensi-siklus]';
  seen.add(value);
  if (Array.isArray(value)) return value.slice(0, 64).map(v => normalisasi(v, seen, depth + 1));
  const out = {};
  let entries;
  try { entries = Object.entries(value).slice(0, 64); }
  catch { return '[objek-tidak-dapat-dibaca]'; }
  for (const [key, item] of entries) {
    if (/password|token|secret|credential|private.?key|authorization/i.test(key)) {
      out[key] = '[disamarkan]';
    } else {
      try { out[key] = normalisasi(item, seen, depth + 1); }
      catch { out[key] = '[nilai-tidak-dapat-dibaca]'; }
    }
  }
  return out;
}

export function buatLayananLogKernel({
  kapasitas = 256,
  jam = () => new Date().toISOString(),
  sink = null
} = {}) {
  if (!Number.isSafeInteger(kapasitas) || kapasitas < 1 || kapasitas > 100000) {
    throw new RangeError('Kapasitas log harus bilangan bulat 1–100000.');
  }
  if (typeof jam !== 'function') throw new TypeError('jam harus berupa fungsi.');
  if (sink !== null && typeof sink !== 'function') throw new TypeError('sink harus fungsi atau null.');

  const buffer = [];
  const pelanggan = new Set();
  const audit = [];
  const statistik = {
    dibuat: 0, dibuang: 0, subscriberGagal: 0,
    flushBerhasil: 0, flushGagal: 0
  };
  let urutan = 0;
  let urutanTersimpan = 0;
  let flushAktif = false;

  function rekamAudit(entry) {
    audit.push(entry);
    if (audit.length > kapasitas * 2) audit.shift();
  }

  function catat(level, pesan, konteks = {}) {
    const tingkat = typeof level === 'string' ? level.toUpperCase() : '';
    if (!memiliki(TINGKAT, tingkat)) return hasil(['Tingkat log tidak dikenal.']);
    if (typeof pesan !== 'string' || pesan.trim().length === 0) {
      return hasil(['Pesan log harus berupa teks yang tidak kosong.']);
    }
    if (!objek(konteks)) return hasil(['Konteks log harus berupa objek.']);

    let waktu;
    try {
      const nilaiWaktu = jam();
      waktu = nilaiWaktu instanceof Date ? nilaiWaktu.toISOString() : String(nilaiWaktu);
      if (!waktu || waktu.length > 128) throw new Error('waktu tidak valid');
    } catch {
      return hasil(['Penyedia waktu gagal menghasilkan timestamp yang valid.']);
    }

    const event = Object.freeze({
      skema: 'nusantara.kernel-log.v1',
      id: 'NUS-LOG-' + String(urutan + 1).padStart(8, '0'),
      urutan: ++urutan,
      waktu,
      tingkat,
      nilaiTingkat: TINGKAT[tingkat],
      pesan: pesan.trim().slice(0, 4096),
      konteks: bekukan(normalisasi(konteks))
    });

    if (buffer.length >= kapasitas) {
      buffer.shift();
      statistik.dibuang++;
    }
    buffer.push(event);
    statistik.dibuat++;
    rekamAudit({ aksi: 'LOG_DICATAT', id: event.id, tingkat });

    for (const callback of [...pelanggan]) {
      try { callback(event); }
      catch { statistik.subscriberGagal++; }
    }
    return hasil([], { event });
  }

  function ambil({ level = null, minLevel = null, setelahUrutan = 0, limit = kapasitas } = {}) {
    if (level !== null && !memiliki(TINGKAT, String(level).toUpperCase())) {
      return hasil(['Filter tingkat log tidak dikenal.']);
    }
    if (minLevel !== null && !memiliki(TINGKAT, String(minLevel).toUpperCase())) {
      return hasil(['Filter minimum tingkat log tidak dikenal.']);
    }
    if (!Number.isSafeInteger(setelahUrutan) || setelahUrutan < 0) {
      return hasil(['setelahUrutan harus bilangan bulat nonnegatif.']);
    }
    if (!Number.isSafeInteger(limit) || limit < 1 || limit > kapasitas) {
      return hasil(['limit harus berada dalam rentang 1 sampai kapasitas buffer.']);
    }
    const exact = level === null ? null : String(level).toUpperCase();
    const minimum = minLevel === null ? null : TINGKAT[String(minLevel).toUpperCase()];
    const events = buffer.filter(event =>
      event.urutan > setelahUrutan &&
      (exact === null || event.tingkat === exact) &&
      (minimum === null || event.nilaiTingkat >= minimum)
    ).slice(-limit);
    return hasil([], { jumlah: events.length, events: events.map(salinEvent) });
  }

  function cari(teks, { limit = kapasitas } = {}) {
    if (typeof teks !== 'string' || teks.length === 0) return hasil(['Kata pencarian harus berupa teks.']);
    if (!Number.isSafeInteger(limit) || limit < 1 || limit > kapasitas) return hasil(['Limit pencarian tidak valid.']);
    const needle = teks.toLocaleLowerCase();
    const events = buffer.filter(event =>
      event.pesan.toLocaleLowerCase().includes(needle) ||
      JSON.stringify(event.konteks).toLocaleLowerCase().includes(needle)
    ).slice(-limit);
    return hasil([], { jumlah: events.length, events: events.map(salinEvent) });
  }

  function berlangganan(callback) {
    if (typeof callback !== 'function') return hasil(['Subscriber harus berupa fungsi.']);
    pelanggan.add(callback);
    let aktif = true;
    return {
      valid: true,
      berhenti: () => {
        if (!aktif) return false;
        aktif = false;
        return pelanggan.delete(callback);
      }
    };
  }

  async function flush() {
    if (flushAktif) return hasil(['Operasi flush sedang berjalan.'], { status: 'SIBUK' });
    if (!sink) return hasil(['Backend sink belum dipasang.'], { status: 'TANPA_SINK' });
    const batch = buffer.filter(event => event.urutan > urutanTersimpan);
    if (batch.length === 0) return hasil([], { status: 'KOSONG', jumlah: 0 });
    flushAktif = true;
    try {
      const response = await sink(batch.map(event => ({ ...event, konteks: normalisasi(event.konteks) })));
      if (response === false || response?.valid === false) {
        statistik.flushGagal++;
        rekamAudit({ aksi: 'LOG_FLUSH_GAGAL', jumlah: batch.length });
        return hasil(response?.errors ?? ['Sink menolak batch log.'], { status: 'GAGAL', jumlah: batch.length });
      }
      urutanTersimpan = batch[batch.length - 1].urutan;
      statistik.flushBerhasil++;
      rekamAudit({ aksi: 'LOG_FLUSH_BERHASIL', jumlah: batch.length });
      return hasil([], { status: 'TERSIMPAN', jumlah: batch.length, sampaiUrutan: urutanTersimpan });
    } catch (error) {
      statistik.flushGagal++;
      rekamAudit({ aksi: 'LOG_FLUSH_GAGAL', jumlah: batch.length });
      return hasil([error?.message ?? String(error)], { status: 'GAGAL', jumlah: batch.length });
    } finally {
      flushAktif = false;
    }
  }

  function sinkPanic() {
    return ({ teks, report } = {}) => {
      const panicId = report?.id ?? 'tidak-diketahui';
      const detail = Array.isArray(report?.diagnostik) ? report.diagnostik : [];
      const recorded = catat('FATAL', 'Kernel Panic: ' + String(report?.penyebab ?? 'Kesalahan kernel fatal'), {
        crashId: panicId,
        jenis: report?.jenis ?? 'KERNEL_PANIC',
        exception: report?.exception ?? null,
        register: report?.register ?? null,
        diagnostik: detail,
        layarTersedia: typeof teks === 'string' && teks.length > 0
      });
      return recorded.valid;
    };
  }

  function verifikasi() {
    const errors = [];
    if (buffer.length > kapasitas) errors.push('Buffer melampaui kapasitas.');
    for (let i = 1; i < buffer.length; i++) {
      if (buffer[i - 1].urutan >= buffer[i].urutan) errors.push('Urutan log tidak monotonik.');
    }
    if (buffer.some(event => !event.id || !event.waktu || !memiliki(TINGKAT, event.tingkat))) {
      errors.push('Ditemukan event log dengan metadata tidak valid.');
    }
    if (urutanTersimpan > urutan) errors.push('Cursor sink melampaui urutan log.');
    return hasil(errors, { jumlah: buffer.length, kapasitas, urutanTerakhir: urutan, pelanggan: pelanggan.size });
  }

  return Object.freeze({
    catat, ambil, cari, berlangganan, flush, sinkPanic, verifikasi,
    status: () => ({
      jumlah: buffer.length, kapasitas, urutanTerakhir: urutan,
      urutanTersimpan, pelanggan: pelanggan.size, statistik: { ...statistik }
    }),
    ekspor: () => JSON.stringify({
      skema: 'nusantara.kernel-log.export.v1',
      dibuat: new Date().toISOString(),
      status: { jumlah: buffer.length, urutanTerakhir: urutan },
      events: buffer
    }, null, 2),
    audit: () => audit.map(item => ({ ...item })),
    tingkat: () => ({ ...TINGKAT })
  });
}
