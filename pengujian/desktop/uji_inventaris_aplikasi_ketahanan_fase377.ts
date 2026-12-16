import { strict as assert } from 'node:assert';
import { bacaInventarisAplikasiNative } from '../../src/desktop/settings/layanan-manajemen-aplikasi';

async function jalankan() {
  const global = globalThis as typeof globalThis & { window?: unknown };
  const sebelumnya = global.window;
  try {
    global.window = { nusantaraNative: { versiApi: 1, aplikasi: { listar: () => new Promise(() => {}) } } } as never;
    const habisWaktu = await bacaInventarisAplikasiNative(5);
    assert.equal(habisWaktu.berhasil, false);
    assert.match(habisWaktu.pesan ?? '', /terlalu lama merespons/i);
    assert.deepEqual(habisWaktu.aplikasi, []);

    assert.equal((await bacaInventarisAplikasiNative(0)).berhasil, false);
    assert.equal((await bacaInventarisAplikasiNative(60_001)).berhasil, false);

    global.window = { nusantaraNative: { versiApi: 1, aplikasi: { listar: async () => ({
      berhasil: true, aplikasi: [{ id: 'id.nusantara.editor', nama: 'Editor NUSANTARA', versi: '1.0',
        ukuranByte: null, sumber: 'Host', status: 'sehat', izin: [] }],
    }) } } } as never;
    const cepat = await bacaInventarisAplikasiNative(100);
    assert.equal(cepat.berhasil, true);
    assert.equal(cepat.aplikasi[0].id, 'id.nusantara.editor');

    global.window = { nusantaraNative: { versiApi: 1, aplikasi: { listar: async () => { throw new Error('detail privat'); } } } } as never;
    const gagal = await bacaInventarisAplikasiNative(100);
    assert.equal(gagal.berhasil, false);
    assert.doesNotMatch(gagal.pesan ?? '', /detail privat/);
  } finally {
    if (sebelumnya === undefined) Reflect.deleteProperty(global, 'window');
    else global.window = sebelumnya;
  }
  console.log('Fase 377 — batas waktu inventaris aplikasi: LULUS (4 skenario).');
}
void jalankan();
