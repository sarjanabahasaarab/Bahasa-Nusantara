import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';
import { LayananPengaturanDesktop } from '../../src/desktop/settings/layanan-pengaturan';

const component = readFileSync('src/desktop/NusantaraDesktop.tsx', 'utf8');
const styles = readFileSync('src/desktop/NusantaraDesktop.css', 'utf8');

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
  "Layanan sistem native belum tersedia",
  "Kontrol di bawah menyimpan preferensi antarmuka saja",
  "Preferensi Wi-Fi",
  "Preferensi Bluetooth",
  "Preferensi volume",
  "Preferensi kunci layar",
  "Preferensi notifikasi"
]) assert.ok(component.includes(token), `Missing native capability UI behavior: ${token}`);

assert.ok(styles.includes('.nd-native-status'), 'Missing native service status styling.');
assert.ok(styles.includes('.nd-native-status.available'), 'Missing available state styling.');

console.log('Phase 333 — status kapabilitas Pengaturan native: LULUS (10 pemeriksaan)');
