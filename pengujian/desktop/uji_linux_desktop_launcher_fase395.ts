import { strict as assert } from 'node:assert';
import { readFileSync, existsSync } from 'node:fs';

const launcher = readFileSync('native/desktop/linux/launch.sh', 'utf8');
const installer = readFileSync('native/desktop/linux/install.sh', 'utf8');
const desktop = readFileSync('native/desktop/linux/nusantara.desktop', 'utf8');
const build = readFileSync('native/desktop/linux/build.sh', 'utf8');

const checks: Array<[string, RegExp]> = [
  ['Launcher menentukan direktori pemasangan dari lokasinya', /SCRIPT_DIR=/],
  ['Launcher memakai executable host yang dipasang bersama', /HOST=/],
  ['Launcher hanya membuka UI paket yang ditetapkan', /share\/nusantara\/ui\/index\.html/],
  ['Launcher menolak executable yang hilang', /! -x/],
  ['Launcher menolak UI yang hilang', /! -f/],
  ['URI file dibuat dengan encoding URL', /urllib\.parse\.quote/],
  ['Proses host dijalankan secara langsung', /exec "\$HOST" "\$UI_URI"/],
  ['Installer mewajibkan hak administrator', /id -u/],
  ['Installer memerlukan hasil build host', /build\/linux-webkit\/nusantara-webkit-host/],
  ['Installer memasang host dan launcher', /install -Dm755/],
  ['Installer menyalin UI hasil build', /cp -a/],
  ['Installer mendaftarkan aplikasi desktop', /share\/applications\/nusantara\.desktop/],
  ['Desktop entry menjalankan launcher resmi', /Exec=\/usr\/lib\/nusantara\/launch\.sh/],
  ['Build memakai WebKitGTK 4.1', /webkit2gtk-4\.1/],
];

for (const [description, pattern] of checks) {
  assert.match(launcher + '\n' + installer + '\n' + desktop + '\n' + build, pattern, description);
}
assert.ok(existsSync('native/desktop/linux/nusantara_webkit_host.c'));
assert.doesNotMatch(launcher, /eval\s|sh\s+-c|system\s*\(/, 'Launcher tidak boleh mengevaluasi perintah bebas');
console.log(`Fase 395 — launcher desktop Linux: LULUS (${checks.length + 2} pemeriksaan statis)`);
