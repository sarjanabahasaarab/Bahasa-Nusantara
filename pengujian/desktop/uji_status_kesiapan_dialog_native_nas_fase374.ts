import assert from 'node:assert/strict';
import { periksaKesiapanDialogKonfirmasiArsipAuditOS } from '../../src/host/paket/audit-paket-nas-native-confirmation-os';

async function utama() {
  const sukses = async (executable: string, args: string[]) => ({ stdout: executable === 'where.exe' ? 'C:\\Windows\\System32\\WindowsPowerShell\\v1.0\\powershell.exe' : '/usr/bin/' + args[0] });
  const win = await periksaKesiapanDialogKonfirmasiArsipAuditOS({ platform: 'win32', jalankan: sukses });
  assert.equal(win.tersedia, true); assert.equal(win.metode, 'Windows Forms');
  const mac = await periksaKesiapanDialogKonfirmasiArsipAuditOS({ platform: 'darwin', jalankan: sukses });
  assert.equal(mac.tersedia, true); assert.equal(mac.executable, 'osascript');
  const linux = await periksaKesiapanDialogKonfirmasiArsipAuditOS({ platform: 'linux', env: { DISPLAY: ':0' }, jalankan: sukses });
  assert.equal(linux.tersedia, true); assert.equal(linux.sesiGrafis, true);
  let dipanggil = false;
  const headless = await periksaKesiapanDialogKonfirmasiArsipAuditOS({ platform: 'linux', env: {}, jalankan: async () => { dipanggil = true; return { stdout: '/usr/bin/zenity' }; } });
  assert.equal(headless.tersedia, false); assert.equal(headless.sesiGrafis, false); assert.equal(dipanggil, false);
  const hilang = await periksaKesiapanDialogKonfirmasiArsipAuditOS({ platform: 'linux', env: { WAYLAND_DISPLAY: 'wayland-0' }, jalankan: async () => { throw new Error('missing'); } });
  assert.equal(hilang.tersedia, false);
  const tidakDikenal = await periksaKesiapanDialogKonfirmasiArsipAuditOS({ platform: 'freebsd' });
  assert.equal(tidakDikenal.tersedia, false); assert.equal(tidakDikenal.platform, 'tidak_dikenal');
  console.log('Fase 374: 12 pemeriksaan kesiapan dialog native lulus.');
}
await utama();
