import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buatLaporanFondasi, muatKonfigurasi, catatAktivitas } from './fondasi.js';

const akar = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const konfigurasi = muatKonfigurasi(path.join(akar, 'konfigurasi', 'nusantara-os.json'));
const laporan = buatLaporanFondasi(konfigurasi);
const log = path.join(akar, 'data', 'aktivitas.jsonl');

if (laporan.status !== 'VALID') {
  console.error('Fondasi NUSANTARA OS tidak valid:', laporan.masalah.join('; '));
  process.exitCode = 1;
} else {
  catatAktivitas(log, 'Pemeriksaan fondasi berhasil.');
  console.log('NUSANTARA OS — Pemeriksaan Fondasi');
  console.log(JSON.stringify(laporan, null, 2));
}
