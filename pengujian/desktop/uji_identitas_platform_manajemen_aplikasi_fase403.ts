import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';
const ui=readFileSync('src/desktop/ManajemenAplikasiPengaturan.tsx','utf8');
const css=readFileSync('src/desktop/PusatPengaturan.css','utf8');
const catalog=readFileSync('src/desktop/settings/katalog-aplikasi-lintas-platform.ts','utf8');
const checks:Array<[string,RegExp]>=[
 ['UI memakai klasifikasi katalog',/klasifikasikanAplikasiLintasPlatform\(item\)/],
 ['Label platform memakai pemetaan terpusat',/labelPlatformAplikasi\(/],
 ['Asal platform terlihat pada setiap baris',/nsp-app-platform-badge/],
 ['Format paket terlihat',/Format: \{klasifikasikanAplikasiLintasPlatform\(item\)\.formatPaket\.toUpperCase\(\)\}/],
 ['Status runtime terlihat',/Runtime belum tersedia/],
 ['Platform Windows memiliki gaya badge',/platform-windows/],
 ['Platform macOS memiliki gaya badge',/platform-macos/],
 ['Platform Android memiliki gaya badge',/platform-android/],
 ['Platform Linux memiliki gaya badge',/platform-linux/],
 ['Platform NUSANTARA memiliki gaya badge',/platform-nusantara/],
 ['UI tidak mengaktifkan operasi pengelolaan dari metadata',/dapatDikelola: false/],
 ['Sumber inventaris tetap ditampilkan',/Sumber: \{item\.sumber\}/],
];
for(const [name,re] of checks) assert.match(name.includes('gaya')?css:name.includes('metadata')||name.includes('NUSANTARA')?catalog:ui,re,name);
console.log('Fase 403 — identitas platform di Manajemen Aplikasi: LULUS ('+checks.length+' pemeriksaan statis).');
