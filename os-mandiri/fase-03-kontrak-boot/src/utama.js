import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {validasiKontrak,buatRingkasanBoot} from './boot.js';
const akar=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
try {
 const kontrak=JSON.parse(fs.readFileSync(path.join(akar,'konfigurasi','kontrak-boot.json'),'utf8'));
 const hasil=buatRingkasanBoot(kontrak);
 console.log('NUSANTARA OS — Pemeriksaan Kontrak Boot');
 console.log(JSON.stringify(hasil,null,2));
 if (!validasiKontrak(kontrak).valid) process.exitCode=1;
} catch(e) { console.error(`Pemeriksaan gagal: ${e.message}`); process.exitCode=1; }