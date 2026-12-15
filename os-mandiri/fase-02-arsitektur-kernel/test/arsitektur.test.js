import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { validasiArsitektur, buatRingkasanArsitektur, muatArsitektur } from '../src/arsitektur.js';

const akar = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const spesifikasi = JSON.parse(fs.readFileSync(path.join(akar, 'konfigurasi', 'arsitektur-kernel.json'), 'utf8'));

test('spesifikasi resmi arsitektur kernel dinyatakan valid', () => assert.equal(validasiArsitektur(spesifikasi).valid, true));
test('kernel mandiri tanpa kernel induk', () => {
  assert.equal(spesifikasi.basisKernel, 'mandiri');
  assert.equal(spesifikasi.kernelInduk, null);
});
test('target arsitektur x86-64 dan ARM64 tercantum', () => assert.deepEqual(spesifikasi.arsitekturTarget, ['x86_64', 'aarch64']));
test('model kernel modular dinyatakan eksplisit', () => assert.equal(spesifikasi.modelKernel, 'monolitik-modular'));
test('kontrak boot memiliki lima tahap berurutan', () => assert.equal(spesifikasi.kontrakBoot.tahap.length, 5));
test('seluruh sembilan lapisan kernel ditetapkan', () => assert.equal(spesifikasi.lapisan.length, 9));
test('isolasi ruang pengguna diwajibkan', () => assert.equal(spesifikasi.aturan.isolasiRuangPengguna, true));
test('driver di luar kernel diutamakan', () => assert.equal(spesifikasi.aturan.driverDiLuarKernelDiutamakan, true));
test('arsitektur menolak klaim memakai kernel induk', () => {
  const hasil = validasiArsitektur({ ...spesifikasi, basisKernel: 'linux', kernelInduk: 'Linux' });
  assert.equal(hasil.valid, false);
  assert.ok(hasil.masalah.some(m => m.toLowerCase().includes('kernel wajib mandiri')));
});
test('arsitektur menolak target CPU yang tidak didukung', () => assert.equal(validasiArsitektur({ ...spesifikasi, arsitekturTarget: ['x86_64', 'riscv64'] }).valid, false));
test('arsitektur menolak urutan boot yang rusak', () => {
  const rusak = structuredClone(spesifikasi); rusak.kontrakBoot.tahap.reverse();
  assert.equal(validasiArsitektur(rusak).valid, false);
});
test('arsitektur menolak lapisan kernel yang hilang', () => {
  const rusak = structuredClone(spesifikasi); rusak.lapisan = rusak.lapisan.filter(x => x !== 'memori');
  assert.equal(validasiArsitektur(rusak).valid, false);
});
test('ringkasan hanya menampilkan target jika valid', () => {
  assert.equal(buatRingkasanArsitektur(spesifikasi).status, 'VALID');
  const rusak = buatRingkasanArsitektur({ ...spesifikasi, fase: 1 });
  assert.equal(rusak.status, 'TIDAK_VALID');
  assert.deepEqual(rusak.target, []);
});
test('pemuatan spesifikasi menolak JSON rusak', () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nusantara-arsitektur-'));
  const file = path.join(dir, 'rusak.json');
  try { fs.writeFileSync(file, '{rusak'); assert.throws(() => muatArsitektur(file), /Gagal membaca/); }
  finally { fs.rmSync(dir, { recursive: true, force: true }); }
});
test('pemuatan spesifikasi menolak arsitektur yang tidak valid', () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nusantara-arsitektur-'));
  const file = path.join(dir, 'tidak-valid.json');
  try { fs.writeFileSync(file, JSON.stringify({ ...spesifikasi, fase: 99 })); assert.throws(() => muatArsitektur(file), /ditolak/); }
  finally { fs.rmSync(dir, { recursive: true, force: true }); }
});
