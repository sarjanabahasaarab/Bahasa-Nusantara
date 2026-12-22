import { strict as assert } from 'node:assert';
import { bacaInventarisAplikasiNative } from '../../src/desktop/settings/layanan-manajemen-aplikasi';

async function jalankan() {
  const global = globalThis as typeof globalThis & { window?: unknown };
  const sebelumnya = global.window;
  try {
    global.window = {} as never;
    const tanpaHost = await bacaInventarisAplikasiNative();
    assert.equal(tanpaHost.berhasil, false);
    assert.match(tanpaHost.pesan ?? '', /belum menyediakan layanan inventaris/i);
    global.window = { nusantaraNative: { versiApi: 2, aplikasi: { listar: async () => ({ berhasil: true, aplikasi: [] }) } } } as never;
    assert.equal((await bacaInventarisAplikasiNative()).berhasil, false);
    global.window = { nusantaraNative: { versiApi: 1, aplikasi: { listar: async () => ({ berhasil: true, aplikasi: [{ id: 'id.nusantara.editor', nama: 'Editor NUSANTARA', versi: '1.2.0', ukuranByte: 2048, sumber: 'Repositori resmi', status: 'sehat', izin: ['berkas-baca'] }] }) } } } as never;
    const valid = await bacaInventarisAplikasiNative();
    assert.equal(valid.berhasil, true);
    assert.equal(valid.aplikasi.length, 1);
    assert.equal(valid.aplikasi[0].nama, 'Editor NUSANTARA');
    global.window = { nusantaraNative: { versiApi: 1, aplikasi: { listar: async () => ({ berhasil: true, aplikasi: [{ id: 'bad id', nama: 'Tidak valid', versi: '1.0.0', ukuranByte: 0, sumber: 'x', status: 'sehat', izin: [] }] }) } } } as never;
    const rusak = await bacaInventarisAplikasiNative();
    assert.equal(rusak.berhasil, false);
    assert.equal(rusak.aplikasi.length, 0);
    global.window = { nusantaraNative: { versiApi: 1, aplikasi: { listar: async () => ({ berhasil: true, aplikasi: [
      { id: 'id.sama', nama: 'Satu', versi: '1.0.0', ukuranByte: null, sumber: 'x', status: 'tidak-diketahui', izin: [] },
      { id: 'id.sama', nama: 'Dua', versi: '1.0.0', ukuranByte: null, sumber: 'x', status: 'tidak-diketahui', izin: [] },
    ] }) } } } as never;
    const duplikat = await bacaInventarisAplikasiNative();
    assert.equal(duplikat.berhasil, false);
    assert.match(duplikat.pesan ?? '', /duplikat/i);
    assert.equal((await bacaInventarisAplikasiNative(0)).berhasil, false);
    global.window = { nusantaraNative: { versiApi: 1, aplikasi: { listar: () => new Promise(() => {}) } } } as never;
    const macet = await bacaInventarisAplikasiNative(1);
    assert.equal(macet.berhasil, false);
    assert.equal(macet.aplikasi.length, 0);
    assert.match(macet.pesan ?? '', /terlalu lama merespons inventaris/i);
    global.window = { nusantaraNative: { versiApi: 1, aplikasi: { listar: async () => { throw new Error('rahasia host'); } } } } as never;
    const gagal = await bacaInventarisAplikasiNative();
    assert.equal(gagal.berhasil, false);
    assert.doesNotMatch(gagal.pesan ?? '', /rahasia host/);
  } finally {
    if (sebelumnya === undefined) Reflect.deleteProperty(global, 'window');
    else global.window = sebelumnya;
  }
  console.log('Fase 338 — inventaris aplikasi native: LULUS (6 skenario).');
}
void jalankan();
