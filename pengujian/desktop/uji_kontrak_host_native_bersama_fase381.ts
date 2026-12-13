import { strict as assert } from 'node:assert';
import { buatAdapterPengaturanNative } from '../../src/desktop/settings/adapter-pengaturan-native';
import { bacaInventarisAplikasiNative } from '../../src/desktop/settings/layanan-manajemen-aplikasi';
import { LayananPengaturanDesktop } from '../../src/desktop/settings/layanan-pengaturan';

async function utama() {
  const global = globalThis as typeof globalThis & { window?: unknown };
  const sebelumnya = global.window;
  try {
    global.window = { nusantaraNative: {
      versiApi: 1,
      aplikasi: { listar: async () => ({ berhasil: true, aplikasi: [{
        id: 'id.nusantara.editor', nama: 'Editor NUSANTARA', versi: '1.0',
        ukuranByte: null, sumber: 'paket-sistem', status: 'sehat', izin: [],
      }] }) },
      pengaturan: {
        bacaKapabilitas: async () => ({ wifi: true }),
        baca: async (kunci: string) => kunci === 'wifi' ? { berhasil: true, nilai: true } : { berhasil: false, kode: 'TIDAK_DIDUKUNG', pesan: 'Belum didukung' },
        terapkan: async (_kunci: string, nilai: boolean | number | string) => ({ berhasil: true, nilai }),
      },
    } } as never;

    const inventaris = await bacaInventarisAplikasiNative();
    assert.equal(inventaris.berhasil, true, 'Inventaris harus membaca API v1 bersama.');
    assert.equal(inventaris.aplikasi[0].nama, 'Editor NUSANTARA');

    const adapter = buatAdapterPengaturanNative();
    assert.ok(adapter, 'Adapter Pengaturan harus menerima kontrak host yang sama.');
    const pengaturan = new LayananPengaturanDesktop(adapter);
    assert.deepEqual(await pengaturan.baca('wifi'), { berhasil: true, nilai: true });

    global.window = { nusantaraNative: { versiApi: 2, aplikasi: { listar: async () => ({ berhasil: true, aplikasi: [] }) } } } as never;
    assert.equal((await bacaInventarisAplikasiNative()).berhasil, false, 'Versi API asing harus ditolak oleh inventaris.');
    assert.equal(buatAdapterPengaturanNative(), undefined, 'Versi API asing tidak boleh membuat adapter Pengaturan.');

    global.window = { nusantaraNative: { versiApi: 1, aplikasi: { listar: async () => ({ berhasil: true, aplikasi: [] }) } } } as never;
    assert.equal(buatAdapterPengaturanNative(), undefined, 'API tanpa layanan Pengaturan harus ditolak.');
  } finally {
    if (sebelumnya === undefined) Reflect.deleteProperty(global, 'window');
    else global.window = sebelumnya;
  }
  console.log('Fase 381: kontrak host native bersama lulus (6 pemeriksaan).');
}
void utama();
