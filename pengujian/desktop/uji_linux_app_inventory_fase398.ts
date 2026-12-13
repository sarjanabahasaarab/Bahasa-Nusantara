import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';

const source = readFileSync('native/desktop/linux/nusantara_webkit_host.c', 'utf8');
const checks: Array<[string, string]> = [
  ['dpkg hanya memasukkan paket berstatus installed', 'g_strcmp0(g_strstrip(kolom[2]), "installed") == 0'],
  ['Flatpak hanya mengambil aplikasi dan metadata nama/versi', 'flatpak", "list", "--app", "--columns=application,name,version'],
  ['Inventaris Snap memakai daftar paket aktif', 'snap", "list", NULL, NULL'],
  ['Parser Snap melewati kolom whitespace kosong', 'if (*bagian[j]) kolom[ditemukan++] = bagian[j]'],
  ['AppImage pengguna dicari pada ~/Applications', 'g_build_filename(g_get_home_dir(), "Applications"'],
  ['AppImage sistem dicari pada /opt/appimages', '"/opt/appimages"'],
  ['AppImage sistem dicari pada /usr/local/share/appimages', '"/usr/local/share/appimages"'],
  ['AppImage harus berupa berkas reguler', 'S_ISREG(info.st_mode)'],
  ['AppImage harus memiliki bit executable', 'S_IXUSR | S_IXGRP | S_IXOTH'],
  ['Ukuran AppImage diambil dari metadata berkas', '(gint64)info.st_size'],
  ['ID setiap sumber memiliki namespace Linux', 'GString *id = g_string_new("linux.")'],
  ['Inventaris menggabungkan empat sumber', 'inventaris_dpkg(builder, ids, &jumlah);\n  inventaris_flatpak(builder, ids, &jumlah);\n  inventaris_snap(builder, ids, &jumlah);\n  inventaris_appimage(builder, ids, &jumlah);'],
  ['Jumlah keseluruhan dibatasi 2000 entri', '*jumlah >= 2000'],
  ['Keluaran inventaris dibatasi 12 MiB', '12 * 1024 * 1024'],
  ['Proses dipanggil melalui argv tanpa shell', 'g_spawn_sync'],
];
for (const [description, fragment] of checks) assert.ok(source.includes(fragment), description);
assert.ok(!source.includes('system('), 'Inventaris tidak boleh memakai system()');
assert.ok(!source.includes('popen('), 'Inventaris tidak boleh memakai popen()');
console.log(`Fase 398 — inventaris dpkg, Flatpak, Snap, AppImage: LULUS (${checks.length + 2} pemeriksaan statis)`);
