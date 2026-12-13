import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';
const ui=readFileSync('src/desktop/ManajemenAplikasiPengaturan.tsx','utf8');
const css=readFileSync('src/desktop/PusatPengaturan.css','utf8');
const catalog=readFileSync('src/desktop/settings/katalog-aplikasi-lintas-platform.ts','utf8');
const checks:Array<[string,string,RegExp]>=[
 ['UI memakai klasifikasi katalog',ui,/klasifikasikanAplikasiLintasPlatform\\(item\\)/],
 ['Label platform memakai pemetaan terpusat',ui,/labelPlatformAplikasi\\(/],
 ['Asal platform terlihat pada setiap baris',ui,/nsp-app-platform-badge/],
 ['Format paket terlihat',ui,/Format: \\{klasifikasikanAplikasiLintasPlatform\\(item\\)\\.formatPaket\\.toUpperCase\\(\\)\\}/],
 ['Status runtime terlihat',ui,/Runtime belum tersedia/],
 ['Platform Windows memiliki gaya badge',css,/platform-windows/],
 ['Platform macOS memiliki gaya badge',css,/platform-macos/],
 ['Platform Android memiliki gaya badge',css,/platform-android/],
 ['Platform Linux memiliki gaya badge',css,/platform-linux/],
 ['Platform NUSANTARA memiliki gaya badge',css,/platform-nusantara/],
 ['Katalog tidak memberi hak perubahan sistem',catalog,/dapatDikelola: false/],
 ['Sumber inventaris tetap ditampilkan',ui,/Sumber: \\{item\\.sumber\\}/],
];
for(const [name,source,re] of checks) assert.match(source,re,name);
console.log('Fase 403 — identitas platform di Manajemen Aplikasi: LULUS ('+checks.length+' pemeriksaan statis).');
