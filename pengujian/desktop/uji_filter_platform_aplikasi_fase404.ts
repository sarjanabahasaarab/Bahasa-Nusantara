import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';
const ui = readFileSync('src/desktop/ManajemenAplikasiPengaturan.tsx', 'utf8');
const css = readFileSync('src/desktop/PusatPengaturan.css', 'utf8');
const catalog = readFileSync('src/desktop/settings/katalog-aplikasi-lintas-platform.ts', 'utf8');
const checks: Array<[string, string]> = [
  ['Filter semua platform tersedia', "id: 'semua', nama: 'Semua platform'"],
  ['Filter Linux tersedia', "id: 'linux', nama: 'Linux'"],
  ['Filter Windows tersedia', "id: 'windows', nama: 'Windows'"],
  ['Filter macOS tersedia', "id: 'macos', nama: 'macOS'"],
  ['Filter Android tersedia', "id: 'android', nama: 'Android'"],
  ['Filter NUSANTARA OS tersedia', "id: 'nusantara', nama: 'NUSANTARA OS'"],
  ['Platform tak dikenal tetap tersedia', "id: 'tidak-diketahui', nama: 'Tidak diketahui'"],
  ['Klasifikasi platform memakai katalog terpusat', 'klasifikasikanAplikasiLintasPlatform(item).platformAsal'],
  ['Jumlah platform dihitung dari inventaris', 'aplikasi.filter(item => kelompokPlatform(item) === platform.id).length'],
  ['Filter platform memiliki state', "useState<PlatformFilter>('semua')"],
  ['Filter platform dapat dipilih', 'setPlatformAktif(platform.id)'],
  ['Status aksesibel menggunakan aria-pressed', 'aria-pressed={platformAktif === platform.id}'],
  ['Pencarian dan filter sumber tetap digabung', 'cocokPencarian'],
  ['Filter platform digabung dengan sumber', "platformAktif === 'semua' || kelompokPlatform(item) === platformAktif"],
  ['Jumlah hasil menampilkan platform aktif', 'PLATFORM_FILTER.find(item => item.id === platformAktif)?.nama'],
];
for (const [description, needle] of checks) assert.ok(ui.includes(needle), description);
assert.ok(catalog.includes('dapatDikelola: false'), 'Katalog tidak memberi hak pengelolaan');
assert.ok(ui.includes('role="group" aria-label="Saring berdasarkan platform asal"'));
assert.ok(css.includes('.nsp-app-platform-filters'));
assert.ok(css.includes('.nsp-app-platform-filter:focus-visible'));
assert.ok(css.includes('.nsp-app-platform-filter.active'));
console.log('Fase 404 — filter platform Manajemen Aplikasi: LULUS (' + (checks.length + 4) + ' pemeriksaan statis).');
