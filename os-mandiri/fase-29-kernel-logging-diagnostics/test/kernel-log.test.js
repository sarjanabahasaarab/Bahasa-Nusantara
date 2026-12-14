import test from 'node:test';
import assert from 'node:assert/strict';
import { buatLayananLogKernel } from '../src/kernel-log.js';

test('mencatat event dengan ID dan urutan monotonik', () => {
  const log = buatLayananLogKernel({ jam: () => '2026-12-14T00:00:00.000Z' });
  const a = log.catat('INFO', 'Kernel mulai');
  const b = log.catat('DEBUG', 'Memuat subsistem');
  assert.equal(a.valid, true);
  assert.equal(a.event.id, 'NUS-LOG-00000001');
  assert.equal(b.event.urutan, 2);
  assert.equal(a.event.waktu, '2026-12-14T00:00:00.000Z');
});

test('menolak level, pesan, dan konteks yang tidak valid', () => {
  const log = buatLayananLogKernel();
  assert.equal(log.catat('UNKNOWN', 'x').valid, false);
  assert.equal(log.catat('INFO', '').valid, false);
  assert.equal(log.catat('INFO', 'x', []).valid, false);
});

test('menolak konfigurasi kapasitas dan callback yang tidak valid', () => {
  assert.throws(() => buatLayananLogKernel({ kapasitas: 0 }), RangeError);
  assert.throws(() => buatLayananLogKernel({ sink: true }), TypeError);
  assert.throws(() => buatLayananLogKernel({ jam: 1 }), TypeError);
});

test('buffer melingkar membuang event terlama saat penuh', () => {
  const log = buatLayananLogKernel({ kapasitas: 2 });
  log.catat('INFO', 'satu');
  log.catat('INFO', 'dua');
  log.catat('INFO', 'tiga');
  const result = log.ambil();
  assert.deepEqual(result.events.map(x => x.pesan), ['dua', 'tiga']);
  assert.equal(log.status().statistik.dibuang, 1);
});

test('filter tingkat exact, minimum, dan urutan', () => {
  const log = buatLayananLogKernel();
  log.catat('DEBUG', 'debug');
  log.catat('WARN', 'warning');
  log.catat('ERROR', 'error');
  assert.deepEqual(log.ambil({ level: 'WARN' }).events.map(x => x.pesan), ['warning']);
  assert.deepEqual(log.ambil({ minLevel: 'WARN' }).events.map(x => x.pesan), ['warning', 'error']);
  assert.deepEqual(log.ambil({ setelahUrutan: 1 }).events.map(x => x.pesan), ['warning', 'error']);
});

test('pencarian menemukan teks pada pesan dan konteks', () => {
  const log = buatLayananLogKernel();
  log.catat('INFO', 'Perangkat terdeteksi', { bus: 'PCIe' });
  assert.equal(log.cari('pcie').jumlah, 1);
  assert.equal(log.cari('perangkat').jumlah, 1);
});

test('redaksi field rahasia diterapkan sebelum masuk buffer', () => {
  const log = buatLayananLogKernel();
  log.catat('INFO', 'Login', { accessToken: 'rahasia', password: 'rahasia2', aman: true });
  const context = log.ambil().events[0].konteks;
  assert.equal(context.accessToken, '[disamarkan]');
  assert.equal(context.password, '[disamarkan]');
  assert.equal(context.aman, true);
});

test('normalisasi aman menangani BigInt, siklus, dan kedalaman', () => {
  const log = buatLayananLogKernel();
  const context = { address: 0xffffn };
  context.self = context;
  log.catat('DEBUG', 'snapshot', context);
  const saved = log.ambil().events[0].konteks;
  assert.equal(saved.address, '0xffff');
  assert.equal(saved.self, '[referensi-siklus]');
});

test('subscriber menerima event dan dapat berhenti', () => {
  const log = buatLayananLogKernel();
  const seen = [];
  const sub = log.berlangganan(event => seen.push(event.id));
  log.catat('INFO', 'satu');
  assert.equal(sub.berhenti(), true);
  log.catat('INFO', 'dua');
  assert.equal(sub.berhenti(), false);
  assert.equal(seen.length, 1);
});

test('kegagalan subscriber tidak menghentikan pencatatan', () => {
  const log = buatLayananLogKernel();
  log.berlangganan(() => { throw new Error('subscriber rusak'); });
  const result = log.catat('ERROR', 'tetap tercatat');
  assert.equal(result.valid, true);
  assert.equal(log.status().statistik.subscriberGagal, 1);
});

test('flush mengirim batch dan menandai cursor tersimpan', async () => {
  let sent = [];
  const log = buatLayananLogKernel({ sink: async batch => { sent = batch; return true; } });
  log.catat('INFO', 'boot');
  log.catat('WARN', 'driver');
  const result = await log.flush();
  assert.equal(result.status, 'TERSIMPAN');
  assert.equal(sent.length, 2);
  assert.equal(log.status().urutanTersimpan, 2);
  assert.equal((await log.flush()).status, 'KOSONG');
});

test('flush gagal tidak memajukan cursor sehingga batch dapat dicoba ulang', async () => {
  let calls = 0;
  const log = buatLayananLogKernel({ sink: async () => { calls++; throw new Error('disk penuh'); } });
  log.catat('ERROR', 'crash');
  assert.equal((await log.flush()).status, 'GAGAL');
  assert.equal(log.status().urutanTersimpan, 0);
  assert.equal((await log.flush()).status, 'GAGAL');
  assert.equal(calls, 2);
});

test('flush tanpa sink dan reentrant flush ditangani jelas', async () => {
  const noSink = buatLayananLogKernel();
  assert.equal((await noSink.flush()).status, 'TANPA_SINK');
  let log;
  log = buatLayananLogKernel({ sink: async () => {
    assert.equal((await log.flush()).status, 'SIBUK');
    return true;
  } });
  log.catat('INFO', 'uji');
  assert.equal((await log.flush()).status, 'TERSIMPAN');
});

test('adapter Phase 28 mencatat Kernel Panic sebagai FATAL', () => {
  const log = buatLayananLogKernel();
  const sink = log.sinkPanic();
  assert.equal(sink({ teks: 'KERNEL PANIC', report: {
    id: 'NUS-CRASH-000001', penyebab: 'Invalid Opcode', jenis: 'KERNEL_PANIC',
    diagnostik: ['exception diterima']
  } }), true);
  const event = log.ambil({ minLevel: 'FATAL' }).events[0];
  assert.match(event.pesan, /Invalid Opcode/);
  assert.equal(event.konteks.crashId, 'NUS-CRASH-000001');
});

test('ekspor JSON dapat dibaca kembali', () => {
  const log = buatLayananLogKernel();
  log.catat('INFO', 'siap');
  const data = JSON.parse(log.ekspor());
  assert.equal(data.skema, 'nusantara.kernel-log.export.v1');
  assert.equal(data.events.length, 1);
});

test('verifikasi memeriksa konsistensi buffer', () => {
  const log = buatLayananLogKernel({ kapasitas: 2 });
  log.catat('INFO', 'satu');
  log.catat('INFO', 'dua');
  assert.equal(log.verifikasi().valid, true);
  assert.equal(log.verifikasi().jumlah, 2);
});

test('menolak nama properti bawaan sebagai tingkat log', () => {
  const log = buatLayananLogKernel();
  assert.equal(log.catat('toString', 'tidak valid').valid, false);
  assert.equal(log.catat('__proto__', 'tidak valid').valid, false);
});

test('subscriber dan hasil pencarian tidak dapat mengubah buffer internal', () => {
  const log = buatLayananLogKernel();
  log.berlangganan(event => {
    assert.equal(Object.isFrozen(event.konteks), true);
    try { event.konteks.subsystem = 'diubah'; } catch {}
  });
  log.catat('INFO', 'kernel boot', { subsystem: 'boot' });
  const found = log.cari('boot');
  found.events[0].konteks.subsystem = 'palsu';
  assert.equal(log.ambil().events[0].konteks.subsystem, 'boot');
});

test('audit tetap dibatasi ketika sink terus gagal', async () => {
  const log = buatLayananLogKernel({ kapasitas: 1, sink: async () => { throw new Error('gagal'); } });
  for (let i = 0; i < 8; i++) {
    log.catat('ERROR', 'kejadian ' + i);
    await log.flush();
  }
  assert.ok(log.audit().length <= 2);
});
