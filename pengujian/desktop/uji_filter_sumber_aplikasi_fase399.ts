import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';
const ui = readFileSync('src/desktop/ManajemenAplikasiPengaturan.tsx', 'utf8');
const css = readFileSync('src/desktop/PusatPengaturan.css', 'utf8');
const checks: Array<[string, RegExp]> = [
 ['Semua sumber tersedia', /id: 'semua', nama: 'Semua sumber'/],
 ['Paket Debian tersedia', /id: 'dpkg', nama: 'Paket Debian'/],
 ['Flatpak tersedia', /id: 'flatpak', nama: 'Flatpak'/],
 ['Snap tersedia', /id: 'snap', nama: 'Snap'/],
 ['AppImage tersedia', /id: 'appimage', nama: 'AppImage'/],
 ['Sumber lain tetap ditampilkan', /id: 'lainnya', nama: 'Lainnya'/],
 ['Namespace dpkg dikenali', /linux\.dpkg\./],
 ['Namespace Flatpak dikenali', /linux\.flatpak\./],
 ['Namespace Snap dikenali', /linux\.snap\./],
 ['Namespace AppImage dikenali', /linux\.appimage\./],
 ['Jumlah sumber dihitung dari inventaris', /aplikasi\.filter\(item => kelompokSumber\(item\) === sumber\.id\)\.length/],
 ['Pencarian tetap menjadi bagian filter gabungan', /cocokPencarian/],
 ['Kondisi filter sumber tetap ada', /sumberAktif === 'semua'/],
 ['Filter sumber membandingkan kelompok aplikasi', /kelompokSumber\\(item\\) === sumberAktif/],
 ['Tombol menyatakan status terpilih', /aria-pressed=\{sumberAktif === sumber\.id\}/],
 ['Jumlah hasil diumumkan', /aria-live="polite"/],
 ['Klik filter memperbarui pilihan', /setSumberAktif\(sumber\.id\)/],
];
for (const [description, pattern] of checks) assert.match(ui, pattern, description);
assert.match(css, /\.nsp-app-sources/);
assert.match(css, /\.nsp-app-source:focus-visible/);
assert.match(ui, /bacaInventarisAplikasiNative\(\)/);
console.log('Fase 399 — filter sumber aplikasi Pengaturan: LULUS (' + (checks.length + 3) + ' pemeriksaan statis)');
