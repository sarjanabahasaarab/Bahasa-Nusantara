import assert from 'node:assert/strict';
import { bacaInventarisAplikasiHost } from '../../src/host/aplikasi/inventaris-aplikasi-native';

async function utama() {
  let panggilan: { program: string; argumen: string[]; timeout: number; maxBuffer: number } | undefined;
  const linux = await bacaInventarisAplikasiHost({
    platform: 'linux',
    jalankan: async (program, argumen, opsi) => {
      panggilan = { program, argumen, timeout: opsi.timeout, maxBuffer: opsi.maxBuffer };
      return { stdout: 'nusantara-editor:amd64\t1.2.0\nperamban-nusantara\t2.0.1\n' };
    },
  });
  assert.equal(linux.berhasil, true);
  assert.equal(linux.aplikasi.length, 2);
  assert.equal(linux.aplikasi[0].nama, 'nusantara-editor:amd64');
  assert.equal(linux.aplikasi[0].versi, '1.2.0');
  assert.equal(linux.aplikasi[0].status, 'tidak-diketahui');
  assert.equal(panggilan?.program, 'dpkg-query');
  assert.equal(panggilan?.timeout, 15_000);
  assert.ok(panggilan?.maxBuffer);

  const windows = await bacaInventarisAplikasiHost({
    platform: 'win32',
    jalankan: async () => ({ stdout: JSON.stringify([
      { DisplayName: 'NUSANTARA OS', DisplayVersion: '0.1', PSChildName: 'NUSANTARA' },
      { DisplayName: 'Editor', DisplayVersion: '1.0', PSChildName: 'EDITOR' },
    ]) }),
  });
  assert.equal(windows.berhasil, true);
  assert.equal(windows.aplikasi.length, 2);
  assert.equal(windows.aplikasi[0].nama, 'NUSANTARA OS');

  const mac = await bacaInventarisAplikasiHost({
    platform: 'darwin',
    jalankan: async () => ({ stdout: JSON.stringify({ _items: [
      { _name: 'Safari', version: '18.0', path: '/Applications/Safari.app' },
    ] }) }),
  });
  assert.equal(mac.berhasil, true);
  assert.equal(mac.aplikasi[0].nama, 'Safari');

  const gagal = await bacaInventarisAplikasiHost({
    platform: 'linux',
    jalankan: async () => { throw new Error('detail internal tidak boleh bocor'); },
  });
  assert.equal(gagal.berhasil, false);
  assert.match(gagal.pesan ?? '', /gagal dibaca/i);

  const takDidukung = await bacaInventarisAplikasiHost({ platform: 'freebsd' as never });
  assert.equal(takDidukung.berhasil, false);
  console.log('Fase 378: seluruh pemeriksaan inventaris native lulus.');
}
void utama();
