import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';

const source = readFileSync('native/desktop/linux/nusantara_webkit_host.c', 'utf8');
const inventory = readFileSync('src/host/aplikasi/host-inventaris-aplikasi.ts', 'utf8');
const contract = readFileSync('src/desktop/settings/layanan-manajemen-aplikasi.ts', 'utf8');

const checks: Array<[string, RegExp]> = [
  ['Bridge hanya menerbitkan metode daftar aplikasi', /aplikasi=Object\.freeze\(\{listar:\(\)=>call\('aplikasiDaftar'\)\}\)/],
  ['Router native hanya menerima metode aplikasiDaftar tanpa argumen', /g_strcmp0\(method, "aplikasiDaftar"\).*json_array_get_length\(args\) == 0/s],
  ['Inventaris memakai dpkg-query tetap', /jalankan\("dpkg-query", "-W",\\s*"-f=/],
  ['Inventaris tidak menjalankan shell', /g_spawn_sync/],
  ['Inventaris dibatasi maksimal 2000 entri', /jumlah < 2000/],
  ['Inventaris hanya memasukkan paket berstatus installed', /Status-Status.*installed|installed.*Status-Status/s],
  ['Keluaran katalog dibatasi 12 MiB', /12 \* 1024 \* 1024/],
  ['ID paket dinormalisasi', /id_paket_aman/],
  ['ID inventaris diawali namespace Linux', /g_string_new\("linux\."/],
  ['Metadata inventaris mengikuti kontrak ukuran null', /"ukuranByte".*json_builder_add_null_value/s],
  ['Metadata inventaris menandai status belum diketahui', /"tidak-diketahui"/],
  ['Metadata inventaris menyebut sumber dpkg', /"dpkg"/],
  ['Host API aplikasi hanya memiliki metode listar', /listar\(\): Promise<HasilInventarisNative>/],
  ['Validasi inventaris membatasi jumlah item', /hasil\.aplikasi\.length > 2000/],
  ['Kontrak UI tidak membuka operasi hapus atau instal', /Operasi install\/uninstall tetap terkunci/],
];

for (const [description, pattern] of checks) {
  assert.match(source + '\n' + inventory + '\n' + contract, pattern, description);
}
assert.doesNotMatch(source, /system\s*\(|popen\s*\(/, 'Inventaris tidak boleh memakai shell');
console.log(`Fase 396 — inventaris aplikasi Linux hanya-baca: LULUS (${checks.length + 1} pemeriksaan statis)`);
