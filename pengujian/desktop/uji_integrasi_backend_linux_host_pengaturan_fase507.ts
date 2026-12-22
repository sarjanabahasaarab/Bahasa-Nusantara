import assert from 'node:assert/strict';
import { BackendPengaturanLinux } from '../../src/host/pengaturan/backend-linux-pengaturan';
import { buatHostPengaturan } from '../../src/host/pengaturan/host-layanan-pengaturan';
import { buatHostAPIv1 } from '../../src/host/host-api-v1';
import { jalankanPermintaanHostAPIV1 } from '../../src/host/router-host-api-v1';

let wifi = true;
let bluetooth = false;
let volume = 55;
const perintah: string[] = [];
const jalankan = (nama: string, argumen: readonly string[]) => {
  perintah.push(`${nama} ${argumen.join(' ')}`);
  if (nama === 'nmcli' && argumen.join(' ') === 'radio wifi') {
    return { status: 0, stdout: wifi ? 'enabled\\n' : 'disabled\\n' };
  }
  if (nama === 'nmcli' && argumen[0] === 'radio' && argumen[1] === 'wifi') {
    wifi = argumen[2] === 'on';
    return { status: 0, stdout: '' };
  }
  if (nama === 'bluetoothctl' && argumen[0] === 'show') {
    return { status: 0, stdout: `Powered: ${bluetooth ? 'yes' : 'no'}\\n` };
  }
  if (nama === 'bluetoothctl' && argumen[0] === 'power') {
    bluetooth = argumen[1] === 'on';
    return { status: 0, stdout: 'Changing power succeeded' };
  }
  if (nama === 'wpctl' && argumen[0] === 'get-volume') {
    return { status: 0, stdout: `Volume: ${(volume / 100).toFixed(2)}\\n` };
  }
  if (nama === 'wpctl' && argumen[0] === 'set-volume') {
    volume = Math.round(Number(argumen[2]) * 100);
    return { status: 0, stdout: '' };
  }
  return { status: 127, stdout: '' };
};

const backend = new BackendPengaturanLinux({ platform: 'linux', jalankan });
const hostDitolak = buatHostPengaturan(backend).pengaturan;
const apiDitolak = buatHostAPIv1({ pengaturan: hostDitolak });
const bacaDitolak = await jalankanPermintaanHostAPIV1(apiDitolak, {
  tipe: 'host:permintaan', id: 'uji-tolak', layanan: 'pengaturan',
  metode: 'terapkan', argumen: ['wifi', false],
});
assert.equal(bacaDitolak.berhasil, true);
assert.equal((bacaDitolak.data as { berhasil: boolean }).berhasil, false);
assert.equal(wifi, true, 'Backend tidak boleh mengubah radio tanpa otorisasi.');

const host = buatHostPengaturan(backend, () => true).pengaturan;
const api = buatHostAPIv1({ pengaturan: host });
const rpc = (metode: string, argumen: unknown[] = []) => jalankanPermintaanHostAPIV1(api, {
  tipe: 'host:permintaan', id: 'uji-linux-host', layanan: 'pengaturan', metode, argumen,
});
const kapabilitas = await rpc('bacaKapabilitas');
assert.equal(kapabilitas.berhasil, true);
assert.deepEqual(kapabilitas.data, { wifi: true, bluetooth: true, volume: true });

const ubahWifi = await rpc('terapkan', ['wifi', false]);
assert.equal(ubahWifi.berhasil, true);
assert.deepEqual(ubahWifi.data, { berhasil: true, nilai: false });
assert.equal(wifi, false, 'Perubahan harus mencapai backend dan diverifikasi ulang.');

const bacaVolume = await rpc('baca', ['volume']);
assert.deepEqual(bacaVolume.data, { berhasil: true, nilai: 55 });
const ubahVolume = await rpc('terapkan', ['volume', 72]);
assert.deepEqual(ubahVolume.data, { berhasil: true, nilai: 72 });
assert.equal(volume, 72);

const metodeTerlarang = await rpc('jalankanPerintah', ['rm', '-rf']);
assert.equal(metodeTerlarang.berhasil, false, 'Router harus menolak metode arbitrer.');
const argumenBerlebih = await rpc('terapkan', ['wifi', false, 'tambahan']);
assert.equal(argumenBerlebih.berhasil, false, 'Router harus menolak argumen tambahan.');
assert.equal(perintah.some(item => item.startsWith('rm ')), false);

const platformLain = new BackendPengaturanLinux({ platform: 'win32', jalankan });
const kapabilitasLain = await platformLain.kapabilitas();
assert.deepEqual(kapabilitasLain, {});
console.log('Integrasi backend Pengaturan Linux → Host API v1: 12 pemeriksaan lulus.');
