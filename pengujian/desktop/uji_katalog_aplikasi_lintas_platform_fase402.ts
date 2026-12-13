import assert from 'node:assert/strict';
import { klasifikasikanAplikasiLintasPlatform, labelPlatformAplikasi } from '../../src/desktop/settings/katalog-aplikasi-lintas-platform';

const linux = klasifikasikanAplikasiLintasPlatform({ id: 'linux.dpkg.firefox', sumber: 'dpkg' });
assert.equal(linux.platformAsal, 'linux');
assert.equal(linux.formatPaket, 'deb');
assert.equal(linux.kesiapanRuntime, 'native-host');

const flatpak = klasifikasikanAplikasiLintasPlatform({ id: 'linux.flatpak.org.example.App', sumber: 'flatpak' });
assert.equal(flatpak.platformAsal, 'linux');
assert.equal(flatpak.formatPaket, 'flatpak');

const win = klasifikasikanAplikasiLintasPlatform({ id: 'windows.office', sumber: 'MSI' });
assert.equal(win.platformAsal, 'windows');
assert.equal(win.formatPaket, 'msi');
assert.equal(win.kesiapanRuntime, 'runtime-belum-tersedia');

const mac = klasifikasikanAplikasiLintasPlatform({ id: 'macos.pages', sumber: 'dmg' });
assert.equal(mac.platformAsal, 'macos');
assert.equal(mac.formatPaket, 'dmg');

const android = klasifikasikanAplikasiLintasPlatform({ id: 'android.whatsapp', sumber: 'apk' });
assert.equal(android.platformAsal, 'android');
assert.equal(android.formatPaket, 'apk');

const nas = klasifikasikanAplikasiLintasPlatform({ id: 'nusantara.editor', sumber: 'nas' });
assert.equal(nas.platformAsal, 'nusantara');
assert.equal(nas.formatPaket, 'nas');
assert.equal(nas.kesiapanRuntime, 'native-host');

const unknown = klasifikasikanAplikasiLintasPlatform({ id: 'app.unknown', sumber: 'store pihak ketiga' });
assert.equal(unknown.platformAsal, 'tidak-diketahui');
assert.equal(unknown.formatPaket, 'tidak-diketahui');
assert.equal(unknown.kesiapanRuntime, 'tidak-diketahui');

for (const item of [linux, flatpak, win, mac, android, nas, unknown]) {
  assert.equal(item.dapatDikelola, false, 'Klasifikasi tidak boleh membuka operasi install/uninstall');
  assert.ok(item.keterangan.length > 0);
}
assert.equal(labelPlatformAplikasi('nusantara'), 'NUSANTARA OS');
console.log('Fase 402 — katalog identitas aplikasi lintas platform: LULUS (24 pemeriksaan).');
