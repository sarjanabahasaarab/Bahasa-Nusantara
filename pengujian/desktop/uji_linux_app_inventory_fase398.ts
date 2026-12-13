import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';

const source = readFileSync('native/desktop/linux/nusantara_webkit_host.c', 'utf8');
const checks: Array<[string, RegExp]> = [
  ['Inventaris dpkg tetap hanya memasukkan paket terpasang', /inventaris_dpkg[\\s\\S]*Status-Status[\\s\\S]*installed/],
  ['Inventaris Flatpak memakai daftar aplikasi, bukan runtime', /flatpak", "list", "--app", "--columns=application,name,version/],
  ['ID Flatpak dipisahkan dari ID paket dpkg', /tambah_aplikasi\\(builder, ids, jumlah, "flatpak"/],
  ['Inventaris Snap membaca paket aktif', /snap", "list", NULL, NULL/],
  ['Parser Snap melewati kolom whitespace kosong', /ditemukan < 3/],
  ['ID Snap dipisahkan dari ID sumber lain', /tambah_aplikasi\\(builder, ids, jumlah, "snap"/],
  ['AppImage hanya ditemukan di direktori standar pengguna', /g_build_filename\\(g_get_home_dir\\(\\), "Applications"/],
  ['AppImage juga diperiksa di direktori sistem standar', /"\\/opt\\/appimages"/],
  ['AppImage harus berkas reguler dan executable', /S_ISREG\\(info.st_mode\\)[\\s\\S]*S_IXUSR/],
  ['Ukuran AppImage dicatat dari metadata berkas', /gint64\\)info.st_size/],
  ['Sumber paket dipisahkan dalam namespace ID', /g_string_new\\("linux\\."\\)[\\s\\S]*sumber/],
  ['Semua sumber berbagi batas maksimal 2000 aplikasi', /jumlah >= 2000/],
  ['Keluaran inventaris tetap dibatasi 12 MiB', /12 \\* 1024 \\* 1024/],
  ['Pemanggilan program tetap melalui argv tanpa shell', /g_spawn_sync/],
  ['Tidak ada system atau popen', /g_spawn_sync/],
];
for (const [description, pattern] of checks) assert.match(source, pattern, description);
assert.doesNotMatch(source, /system\\s*\\(|popen\\s*\\(/, 'Inventaris tidak boleh menjalankan shell');
console.log(`Fase 398 — inventaris dpkg, Flatpak, Snap, AppImage: LULUS (${checks.length + 1} pemeriksaan statis)`);
