import { strict as assert } from 'node:assert';
import { PengelolaDesktop } from '../../src/gui/core/desktop-shell';

async function main() {
  const desktop = new PengelolaDesktop({ lebar: 1200, tinggi: 800 });
  const a = desktop.buka({ id: 'berkas', judul: 'Berkas', lebar: 640, tinggi: 480, posisiX: 40, posisiY: 50 });
  const b = desktop.buka({ id: 'pengaturan', judul: 'Pengaturan', lebar: 500, tinggi: 400 });
  await Promise.resolve();
  assert.equal(desktop.dapatkanIdAktif(), 'pengaturan');
  assert.equal(desktop.daftar().length, 2);
  assert.equal(desktop.daftar().at(-1)?.id, 'pengaturan');

  assert.equal(desktop.pindahkan('berkas', 90, 110), true);
  assert.equal(a.posisiX, 90);
  assert.equal(a.posisiY, 110);
  assert.equal(desktop.ubahUkuran('berkas', 720, 540), true);
  assert.equal(a.lebar, 720);
  assert.equal(a.tinggi, 540);

  assert.equal(desktop.maksimalkan('berkas'), true);
  assert.equal(a.status, 'dimaksimalkan');
  assert.equal(a.lebar, 1200);
  assert.equal(desktop.pindahkan('berkas', 1, 1), false);
  assert.equal(desktop.pulihkan('berkas'), true);
  assert.equal(a.posisiX, 90);
  assert.equal(a.lebar, 720);

  assert.equal(await desktop.minimalkan('pengaturan'), true);
  assert.equal(b.status, 'diminimalkan');
  assert.equal(await desktop.fokus('pengaturan'), true);
  assert.equal(b.status, 'normal');

  let tahanTutup = true;
  b.onSebelumTutup(() => !tahanTutup);
  assert.equal(await desktop.tutup('pengaturan'), false);
  assert.equal(desktop.dapatkan('pengaturan'), b);
  tahanTutup = false;
  assert.equal(await desktop.tutup('pengaturan'), true);
  assert.equal(desktop.dapatkan('pengaturan'), undefined);
  assert.equal(desktop.dapatkanIdAktif(), 'berkas');

  assert.equal(desktop.pindahkan('berkas', Number.NaN, 0), false);
  assert.equal(desktop.ubahUkuran('berkas', -1, 20), false);
  assert.equal(desktop.daftar().length, 1);
  await desktop.tutupSemua();
  assert.equal(desktop.daftar().length, 0);
  assert.equal(desktop.dapatkanIdAktif(), null);

  assert.throws(() => new PengelolaDesktop({ lebar: 0, tinggi: 800 }), RangeError);

  const kecil = new PengelolaDesktop({ lebar: 320, tinggi: 240 });
  const terlaluBesar = kecil.buka({
    id: 'jendela-besar', judul: 'Jendela Besar',
    lebar: 900, tinggi: 700, posisiX: 900, posisiY: -50,
  });
  assert.equal(terlaluBesar.lebar, 320);
  assert.equal(terlaluBesar.tinggi, 240);
  assert.equal(terlaluBesar.posisiX, 272);
  assert.equal(terlaluBesar.posisiY, 0);

  const minimum = kecil.buka({
    id: 'jendela-minimum', judul: 'Jendela Minimum',
    lebar: 10, tinggi: 10, lebarMin: 100, tinggiMin: 80,
    posisiX: 10000, posisiY: 10000,
  });
  assert.equal(minimum.lebar, 100);
  assert.equal(minimum.tinggi, 80);
  assert.equal(minimum.posisiX, 272);
  assert.equal(minimum.posisiY, 208);

  const tengah = kecil.buka({
    id: 'jendela-tengah', judul: 'Jendela Tengah',
    lebar: 100, tinggi: 80, tengahLayar: true,
  });
  assert.equal(tengah.posisiX, 110);
  assert.equal(tengah.posisiY, 80);

  assert.throws(() => kecil.buka({ id: 'ukuran-nol', judul: 'Tidak Sah', lebar: 0 }), RangeError);
  assert.throws(() => kecil.buka({ id: 'posisi-nan', judul: 'Tidak Sah', posisiX: Number.NaN }), RangeError);
  assert.throws(() => kecil.buka({ id: 'min-luar-layar', judul: 'Tidak Sah', lebarMin: 400 }), RangeError);
  assert.throws(() => kecil.buka({ id: 'min-max-terbalik', judul: 'Tidak Sah', lebarMin: 200, lebarMaks: 100 }), RangeError);
  assert.equal(kecil.daftar().length, 3);
  console.log('Phase 225 desktop window manager: 46 assertions passed');
}
main().catch(error => { console.error(error); process.exitCode = 1; });
