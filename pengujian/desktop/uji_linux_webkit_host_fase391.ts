import { strict as assert } from 'node:assert';
import { readFileSync, existsSync } from 'node:fs';

const source = readFileSync('native/desktop/linux/nusantara_webkit_host.c', 'utf8');
const build = readFileSync('native/desktop/linux/build.sh', 'utf8');
const workflow = readFileSync('.github/workflows/linux-webkit-host.yml', 'utf8');

const checks: Array<[string, RegExp]> = [
  ['WebKit view menggunakan content manager', /webkit_web_view_new_with_user_content_manager/],
  ['Bridge disuntikkan pada dokumen utama', /WEBKIT_USER_CONTENT_INJECT_TOP_FRAME/],
  ['Bridge dipasang sebelum dokumen berjalan', /WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_START/],
  ['API native didaftarkan dengan descriptor window', /Object\.defineProperty\(window,\s*['"]nusantaraNative['"]/],
  ['API native bersifat tidak dapat ditulis', /writable:false/],
  ['API native dibekukan', /Object\.freeze\(\{versiApi:1,pengaturan\}\)/],
  ['Bridge menggunakan kanal pesan WebKit khusus', /messageHandlers\.nusantaraHost\.postMessage/],
  ['API membaca kapabilitas', /bacaKapabilitas/],
  ['Backend Wi-Fi memakai nmcli', /nmcli/],
  ['Backend Bluetooth memakai bluetoothctl', /bluetoothctl/],
  ['Backend volume memakai wpctl', /wpctl/],
  ['Proses native tidak memakai shell', /g_spawn_sync/],
  ['URI awal dibatasi ke sumber tepercaya', /uri_tepercaya/],
  ['Navigasi eksternal ditolak', /webkit_policy_decision_ignore/],
  ['Build memakai WebKitGTK 4.1', /webkit2gtk-4\.1/],
  ['CI memasang header WebKitGTK 4.1', /libwebkit2gtk-4\.1-dev/],
];

for (const [description, pattern] of checks) {
  assert.match(source + '\\n' + build + '\\n' + workflow, pattern, description);
}
assert.doesNotMatch(source, /system\\s*\\(/, 'Tidak boleh menjalankan shell system()');
assert.doesNotMatch(source, /popen\\s*\\(/, 'Tidak boleh membuka shell popen()');
assert.ok(existsSync('native/desktop/linux/smoke.html'), 'Fixture smoke test harus tersedia');

console.log(`Fase 391 — kontrak host Linux WebKitGTK: LULUS (${checks.length + 3} pemeriksaan)`);
