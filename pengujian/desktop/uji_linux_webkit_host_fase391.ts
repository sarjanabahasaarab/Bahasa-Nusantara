import { strict as assert } from 'node:assert';
import { readFileSync, existsSync } from 'node:fs';

const source = readFileSync('native/desktop/linux/nusantara_webkit_host.c', 'utf8');
const build = readFileSync('native/desktop/linux/build.sh', 'utf8');
const workflow = readFileSync('.github/workflows/linux-webkit-host.yml', 'utf8');
const pusatPengaturan = readFileSync('src/desktop/PusatPengaturan.tsx', 'utf8');
const manajemenAplikasi = readFileSync('src/desktop/ManajemenAplikasiPengaturan.tsx', 'utf8');
const layananInventaris = readFileSync('src/desktop/settings/layanan-manajemen-aplikasi.ts', 'utf8');

const checks: Array<[string, RegExp]> = [
  ['WebKit view menggunakan content manager', /webkit_web_view_new_with_user_content_manager/],
  ['Bridge disuntikkan pada dokumen utama', /WEBKIT_USER_CONTENT_INJECT_TOP_FRAME/],
  ['Bridge dipasang sebelum dokumen berjalan', /WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_START/],
  ['API native didaftarkan dengan descriptor window', /Object\.defineProperty\(window,\s*['"]nusantaraNative['"]/],
  ['API native bersifat tidak dapat ditulis', /writable:false/],
  ['API native dibekukan dan memuat inventaris, pengaturan, jaringan, NAS, keamanan, serta status', /Object\.freeze\(\{versiApi:1,aplikasi,pengaturan,jaringan,nas,keamanan,status\}\)/],
  ['Bridge menggunakan kanal pesan WebKit khusus', /messageHandlers\.nusantaraHost\.postMessage/],
  ['Parser menolak akar JSON selain objek', /JSON_NODE_HOLDS_OBJECT\(root\)/],
  ['Parser memvalidasi tipe string ID dan metode', /json_node_get_value_type\(id_node\) == G_TYPE_STRING/],
  ['Argumen kunci diperiksa sebagai string', /json_node_get_value_type\(key_node\) == G_TYPE_STRING/],
  ['Permintaan native memiliki batas waktu 10 detik', /setTimeout\(\(\)=>.*10000/],
  ['Callback penyelesaian bridge tidak dapat ditulis', /writable:false/],
  ['Kegagalan pengiriman membersihkan permintaan', /catch\(e\).*pending\.delete\(id\)/],
  ['API membaca kapabilitas', /bacaKapabilitas/],
  ['Backend Wi-Fi memakai nmcli', /nmcli/],
  ['Backend Bluetooth memakai bluetoothctl', /bluetoothctl/],
  ['Backend volume memakai wpctl', /wpctl/],
  ['Status Ethernet hanya dilaporkan bila perangkat Ethernet terdeteksi', /ethernet_ditemukan[\\s\\S]*ethernetTerhubung/],

  ['Perubahan radio jaringan meminta konfirmasi melalui dialog GTK native', /konfirmasi_perubahan_radio[\s\S]*GTK_DIALOG_MODAL[\s\S]*GTK_MESSAGE_WARNING/],
  ['Dialog radio menolak secara default sampai pengguna menyetujui', /gtk_dialog_set_default_response\(GTK_DIALOG\(dialog\), GTK_RESPONSE_CANCEL\)/],
  ['Operasi radio dibatalkan sebelum perintah sistem dijalankan', /if \(!konfirmasi_perubahan_radio\(state, kunci, nilai_bool\)\)[\s\S]*OPERASI_DIBATALKAN[\s\S]*jalankan\("nmcli"/],
  ['Proses native tidak memakai shell', /g_spawn_sync/],
  ['URI awal dibatasi ke sumber tepercaya', /uri_tepercaya/],
  ['Navigasi eksternal ditolak', /webkit_policy_decision_ignore/],
  ['Navigasi file menyelesaikan symlink sebelum membatasi direktori UI', /realpath\(awal_path, NULL\)[\s\S]*realpath\(tujuan_path, NULL\)/],
  ['URI awal file dikanonisasi ke jalur nyata sebelum WebKit dimulai', /static gchar \*kanonisasi_uri_awal\([\s\S]*g_filename_to_uri\(path_real, NULL, &error\)[\s\S]*int main\([\s\S]*kanonisasi_uri_awal\(argv\[1\]\)/],
  ['Build memakai WebKitGTK 4.1', /webkit2gtk-4\.1/],
  ['CI memasang header WebKitGTK 4.1', /libwebkit2gtk-4\.1-dev/],
  ['Host menyediakan API daftar aplikasi baca-saja', /aplikasi=Object\.freeze\(\{listar:\(\)=>call\('aplikasiDaftar'\)\}\)/],
];

for (const [description, pattern] of checks) {
  assert.match(source + '\\n' + build + '\\n' + workflow, pattern, description);
}
assert.doesNotMatch(source, /system\s*\(/, 'Tidak boleh menjalankan shell system()');
assert.doesNotMatch(source, /popen\s*\(/, 'Tidak boleh membuka shell popen()');
assert.ok(existsSync('native/desktop/linux/smoke.html'), 'Fixture smoke test harus tersedia');

const pemeriksaanPengaturan: Array<[string, boolean]> = [
  ['Pusat Pengaturan memetakan modul aplikasi-terpasang ke halaman Manajemen Aplikasi', /case 'aplikasi-terpasang':\s*return <ManajemenAplikasiPengaturan\s*\/>/.test(pusatPengaturan)],
  ['Halaman membaca inventaris dari layanan native', manajemenAplikasi.includes('bacaInventarisAplikasiNative()')],
  ['Halaman menyediakan pemuatan ulang inventaris', manajemenAplikasi.includes('Muat ulang')],
  ['Halaman menyediakan pencarian aplikasi', manajemenAplikasi.includes('setPencarian')],
  ['Status berhasil hanya mengikuti hasil host yang tervalidasi', manajemenAplikasi.includes('setTersedia(hasil.berhasil)')],
  ['Bridge menyediakan pembacaan status jaringan native', source.includes("const jaringan=Object.freeze({bacaStatus:()=>call('jaringanStatus')")],
  ['Bridge jaringan mengirim permintaan radio ke handler host', source.includes("atur:(k,v)=>call('terapkan',[k,v])")],
  ['Host menjalankan nmcli dengan argumen tetap', source.includes('"DEVICE,TYPE,STATE,CONNECTION", "device", "status"')],
  ['Status Ethernet hanya ditampilkan bila perangkat Ethernet ditemukan', source.includes('ethernet_ditemukan') && source.includes('"ethernetTerhubung"')],
  ['Status internet tidak diklaim tanpa pemeriksaan konektivitas internet', !source.includes('"internetTerhubung"')],

  ['Layanan membatasi inventaris hingga 2000 entri', layananInventaris.includes('data.aplikasi.length > 2000')],
  ['Layanan menolak ID aplikasi duplikat', layananInventaris.includes('new Set(ids).size !== ids.length')],
];
for (const [description, berhasil] of pemeriksaanPengaturan) {
  assert.ok(berhasil, description);
}

assert.ok(source.includes('g_printerr("NUSANTARA_WEBKIT_HOST_ACTIVATE\\n");'), 'Log aktivasi host harus memakai newline C');
assert.ok(source.includes('bukan berkas UI reguler.\\n");'), 'Pesan kegagalan startup harus memakai newline C');
assert.ok(source.includes('g_printerr("NUSANTARA_WEBKIT_HOST_MAIN\\n");'), 'Log utama host harus memakai newline C');

console.log(`Fase 391/397 — host Linux WebKitGTK dan integrasi Manajemen Aplikasi: LULUS (${checks.length + pemeriksaanPengaturan.length + 5} pemeriksaan)`);
