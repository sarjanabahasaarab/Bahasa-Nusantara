import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { IDENTITAS_BAWAAN, validasiKonfigurasi, buatLaporanFondasi, muatKonfigurasi, catatAktivitas } from '../src/fondasi.js';

test('identitas bawaan menyatakan OS mandiri berbahasa Indonesia', () => {
  assert.equal(validasiKonfigurasi(IDENTITAS_BAWAAN).valid, true);
  assert.equal(IDENTITAS_BAWAAN.basisKernel, 'mandiri');
  assert.equal(IDENTITAS_BAWAAN.kernelInduk, null);
  assert.equal(IDENTITAS_BAWAAN.bahasaUtama, 'id-ID');
});
test('laporan fondasi valid berstatus VALID', () => assert.equal(buatLaporanFondasi().status, 'VALID'));
test('konfigurasi menolak versi tidak sah', () => {
  const hasil = validasiKonfigurasi({ ...IDENTITAS_BAWAAN, versi: 'versi-terbaru' });
  assert.equal(hasil.valid, false);
  assert.ok(hasil.masalah.some(m => m.includes('semver')));
});
test('konfigurasi menolak bahasa utama selain Indonesia', () => {
  assert.equal(validasiKonfigurasi({ ...IDENTITAS_BAWAAN, bahasaUtama: 'en-US' }).valid, false);
});
test('konfigurasi menolak ketergantungan kernel induk', () => {
  assert.equal(validasiKonfigurasi({ ...IDENTITAS_BAWAAN, basisKernel: 'linux', kernelInduk: 'Linux' }).valid, false);
});
test('pemuatan konfigurasi membaca JSON dan memvalidasinya', () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nusantara-'));
  try {
    const file = path.join(dir, 'os.json');
    fs.writeFileSync(file, JSON.stringify(IDENTITAS_BAWAAN));
    assert.equal(muatKonfigurasi(file).nama, 'NUSANTARA OS');
    fs.writeFileSync(file, '{rusak');
    assert.throws(() => muatKonfigurasi(file), /JSON yang sah/);
  } finally { fs.rmSync(dir, { recursive: true, force: true }); }
});
test('pencatatan aktivitas membuat direktori dan menulis JSONL', () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nusantara-log-'));
  try {
    const file = path.join(dir, 'log', 'aktivitas.jsonl');
    catatAktivitas(file, 'Fondasi siap', { waktu: new Date('2026-12-14T00:00:00.000Z') });
    assert.deepEqual(JSON.parse(fs.readFileSync(file, 'utf8').trim()), {
      waktu: '2026-12-14T00:00:00.000Z', tingkat: 'INFO', pesan: 'Fondasi siap'
    });
  } finally { fs.rmSync(dir, { recursive: true, force: true }); }
});
test('pencatatan aktivitas menolak pesan kosong dan tingkat tidak dikenal', () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nusantara-log-'));
  try {
    const file = path.join(dir, 'aktivitas.jsonl');
    assert.throws(() => catatAktivitas(file, '  '), /tidak boleh kosong/);
    assert.throws(() => catatAktivitas(file, 'uji', { tingkat: 'DEBUG' }), /tidak dikenal/);
  } finally { fs.rmSync(dir, { recursive: true, force: true }); }
});
