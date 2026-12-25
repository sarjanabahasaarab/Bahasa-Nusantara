import { strict as assert } from 'node:assert';
import { BackendPengaturanLinux } from '../../src/host/pengaturan/backend-linux-pengaturan';

let wifi = true;
let bluetooth = false;
let volume = 65;
let mute = false;
let muteMikrofon = false;
let kecerahan = 72;
const panggilan: Array<{ perintah: string; argumen: string[] }> = [];
const jalankan = (perintah: string, argumen: readonly string[]) => {
  panggilan.push({ perintah, argumen: [...argumen] });
  if (perintah === 'nmcli' && argumen.join(' ') === 'radio wifi') {
    return { status: 0, stdout: wifi ? 'enabled\n' : 'disabled\n' };
  }
  if (perintah === 'nmcli' && argumen[0] === 'radio' && argumen[1] === 'wifi') {
    wifi = argumen[2] === 'on';
    return { status: 0, stdout: '' };
  }
  if (perintah === 'bluetoothctl' && argumen[0] === 'show') {
    return { status: 0, stdout: `Controller 00:11:22:33:44:55\n\tPowered: ${bluetooth ? 'yes' : 'no'}\n` };
  }
  if (perintah === 'bluetoothctl' && argumen[0] === 'power') {
    bluetooth = argumen[1] === 'on';
    return { status: 0, stdout: 'Changing power succeeded' };
  }
  if (perintah === 'wpctl' && argumen[0] === 'get-volume') {
    const mikrofon = argumen[1] === '@DEFAULT_AUDIO_SOURCE@';
    return { status: 0, stdout: `Volume: ${(volume / 100).toFixed(2)}${(mikrofon ? muteMikrofon : mute) ? ' [MUTED]' : ''}\n` };
  }
  if (perintah === 'wpctl' && argumen[0] === 'set-mute') {
    if (argumen[1] === '@DEFAULT_AUDIO_SOURCE@') muteMikrofon = argumen[2] === '1';
    else mute = argumen[2] === '1';
    return { status: 0, stdout: '' };
  }
  if (perintah === 'wpctl' && argumen[0] === 'set-volume') {
    volume = Math.round(Number(argumen[2]) * 100);
    return { status: 0, stdout: '' };
  }
  if (perintah === 'brightnessctl' && argumen[0] === 'get') return { status: 0, stdout: String(kecerahan) };
  if (perintah === 'brightnessctl' && argumen[0] === 'max') return { status: 0, stdout: '100' };
  if (perintah === 'brightnessctl' && argumen[0] === 'set') { kecerahan = Number(argumen[1].replace('%', '')); return { status: 0, stdout: '' }; }
  return { status: 127, stdout: '' };
};

const backend = new BackendPengaturanLinux({ platform: 'linux', jalankan });
assert.deepEqual(await backend.kapabilitas(), { wifi: true, bluetooth: true, volume: true, mute: true, 'mute-mikrofon': true, kecerahan: true });
assert.deepEqual(await backend.baca('wifi'), { berhasil: true, nilai: true });
assert.deepEqual(await backend.baca('bluetooth'), { berhasil: true, nilai: false });
assert.deepEqual(await backend.baca('volume'), { berhasil: true, nilai: 65 });
assert.deepEqual(await backend.baca('mute'), { berhasil: true, nilai: false });
assert.deepEqual(await backend.baca('mute-mikrofon'), { berhasil: true, nilai: false });
mute = true;
assert.deepEqual(await backend.baca('mute'), { berhasil: true, nilai: true });
mute = false;
assert.deepEqual(await backend.baca('kecerahan'), { berhasil: true, nilai: 72 });

assert.deepEqual(await backend.terapkan('wifi', false), { berhasil: true, nilai: false });
assert.deepEqual(await backend.terapkan('bluetooth', true), { berhasil: true, nilai: true });
assert.deepEqual(await backend.terapkan('volume', 42), { berhasil: true, nilai: 42 });
assert.deepEqual(await backend.terapkan('mute', true), { berhasil: true, nilai: true });
assert.deepEqual(await backend.terapkan('mute', false), { berhasil: true, nilai: false });
assert.deepEqual(await backend.terapkan('mute-mikrofon', true), { berhasil: true, nilai: true });
assert.deepEqual(await backend.terapkan('mute-mikrofon', false), { berhasil: true, nilai: false });
assert.equal(panggilan.some(p => p.perintah === 'wpctl' && p.argumen.join(' ') === 'set-mute @DEFAULT_AUDIO_SINK@ 1'), true);
assert.equal(panggilan.some(p => p.perintah === 'wpctl' && p.argumen.join(' ') === 'set-mute @DEFAULT_AUDIO_SOURCE@ 1'), true);
assert.deepEqual(await backend.terapkan('kecerahan', 35), { berhasil: true, nilai: 35 });
assert.equal(panggilan.some(p => p.perintah === 'nmcli' && p.argumen.join(' ') === 'radio wifi off'), true);
assert.equal(panggilan.some(p => p.perintah === 'bluetoothctl' && p.argumen.join(' ') === 'power on'), true);
assert.equal(panggilan.some(p => p.perintah === 'wpctl' && p.argumen[0] === 'set-volume' && p.argumen[2] === '0.42'), true);
assert.equal(panggilan.some(p => p.perintah === 'brightnessctl' && p.argumen[0] === 'set' && p.argumen[1] === '35%'), true);
assert.equal((await backend.terapkan('kecerahan', 101)).berhasil, false);
assert.equal((await backend.terapkan('kecerahan', 35.5)).berhasil, false, 'Kecerahan harus berupa persentase integer agar readback konsisten.');

assert.equal((await backend.terapkan('volume', 101)).berhasil, false);
assert.equal((await backend.terapkan('wifi', 'on')).berhasil, false);
assert.equal((await backend.baca('kunci-layar')).berhasil, false);
assert.deepEqual(await new BackendPengaturanLinux({ platform: 'win32', jalankan }).kapabilitas(), {});
assert.equal((await new BackendPengaturanLinux({ platform: 'darwin', jalankan }).terapkan('wifi', true)).berhasil, false);

const tidakAda = new BackendPengaturanLinux({
  platform: 'linux',
  jalankan: () => ({ status: 127, stdout: '' }),
});
assert.deepEqual(await tidakAda.kapabilitas(), {});
assert.equal((await tidakAda.baca('wifi')).berhasil, false);

const keluaranRusak = new BackendPengaturanLinux({
  platform: 'linux',
  jalankan: () => ({ status: 0, stdout: 'unknown' }),
});
assert.deepEqual(await keluaranRusak.kapabilitas(), {});
assert.equal((await keluaranRusak.baca('bluetooth')).berhasil, false);

console.log('Fase 390 — backend Pengaturan Linux: LULUS (19 pemeriksaan)');
