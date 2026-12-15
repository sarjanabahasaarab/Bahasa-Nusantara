import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { muatArsitektur, buatRingkasanArsitektur } from './arsitektur.js';

const akar = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
try {
  const data = muatArsitektur(path.join(akar, 'konfigurasi', 'arsitektur-kernel.json'));
  console.log('NUSANTARA OS — Pemeriksaan Arsitektur Kernel');
  console.log(JSON.stringify(buatRingkasanArsitektur(data), null, 2));
} catch (galat) {
  console.error(galat.message);
  process.exitCode = 1;
}
