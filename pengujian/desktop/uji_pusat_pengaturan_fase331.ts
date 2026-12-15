import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';

const component = readFileSync('src/desktop/NusantaraDesktop.tsx', 'utf8');
const styles = readFileSync('src/desktop/NusantaraDesktop.css', 'utf8');

for (const token of [
  "settingsSection", "setSettingsSection('tampilan')", "setSettingsSection('jaringan')",
  "setSettingsSection('suara')", "setSettingsSection('keamanan')", "setSettingsSection('akun')",
  "nusantara-desktop-settings-v1", "setWallpaper(w)", "setWifiEnabled",
  "setBluetoothEnabled", "setSoundVolume", "setScreenLockEnabled",
  "setNotificationsEnabled", "setDisplayScale", "setUserName"
]) assert.ok(component.includes(token), `Missing settings behavior: ${token}`);

for (const token of [
  '.nd-settings-nav button.selected', '.nd-setting-row', '.nd-switch',
  '.nd-volume', '.nd-account-field', '.nd-notice'
]) assert.ok(styles.includes(token), `Missing settings style: ${token}`);

console.log('Phase 331 settings navigation and local preference contract: PASS');
