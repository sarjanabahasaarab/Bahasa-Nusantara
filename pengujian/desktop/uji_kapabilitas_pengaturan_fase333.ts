import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';
import { LayananPengaturanDesktop } from '../../src/desktop/settings/layanan-pengaturan';

const component = readFileSync('src/desktop/NusantaraDesktop.tsx', 'utf8');
const settingsComponent = readFileSync('src/desktop/PusatPengaturan.tsx', 'utf8');
const styles = readFileSync('src/desktop/PusatPengaturan.css', 'utf8');

const service = new LayananPengaturanDesktop();
const capabilities = await service.kapabilitas();
assert.deepEqual(capabilities, {}, 'Tanpa adapter native, tidak boleh mengiklankan kapabilitas perangkat.');
const wifi = await service.terapkan('wifi', true);
assert.equal(wifi.berhasil, false, 'Preferensi UI tidak boleh dianggap sebagai operasi radio nyata.');
if (!wifi.berhasil) assert.equal(wifi.kode, 'TIDAK_DIDUKUNG');

for (const token of [
  "LayananPengaturanDesktop",
  "settingsService.kapabilitas()",
  "nativeCapabilities",
  "nativeSettingsAvailable"
]) assert.ok(component.includes(token), `Missing native capability service wiring: ${token}`);

for (const token of [
  "Layanan native belum tersedia",
  "Kontrol perangkat keras belum diaktifkan",
  "Kapabilitas layanan terdeteksi",
  "Pusat kendali seluruh sistem NUSANTARA OS"
]) assert.ok(settingsComponent.includes(token), `Missing unified Settings capability UI: ${token}`);

assert.ok(styles.includes('.nsp-native-banner'), 'Missing native service status styling.');
assert.ok(styles.includes('.nsp-native-banner.available'), 'Missing available state styling.');

console.log('Phase 333 — status kapabilitas Pengaturan native: LULUS (13 pemeriksaan)');
