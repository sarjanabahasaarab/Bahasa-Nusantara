import assert from 'node:assert/strict';
import { buatHostInventarisAplikasi } from '../../src/host/aplikasi/host-inventaris-aplikasi';

async function utama() {
  let jumlahBaca = 0;
  const host = buatHostInventarisAplikasi({
    baca: async () => {
      jumlahBaca++;
      return { berhasil: true, aplikasi: [{
        id: 'linux.editor-nusantara', nama: 'Editor NUSANTARA', versi: '1.0.0',
        ukuranByte: null, sumber: 'dpkg', status: 'tidak-diketahui', izin: [],
      }] };
    },
  });
  assert.equal(host.versiApi, 1);
  const hasil = await host.aplikasi.listar();
  assert.equal(hasil.berhasil, true);
  assert.equal(hasil.aplikasi.length, 1);
  assert.equal(hasil.aplikasi[0].nama, 'Editor NUSANTARA');
  assert.equal(jumlahBaca, 1);

  const gagal = buatHostInventarisAplikasi({ baca: async () => { throw new Error('rahasia internal'); } });
  const hasilGagal = await gagal.aplikasi.listar();
  assert.equal(hasilGagal.berhasil, false);
  assert.deepEqual(hasilGagal.aplikasi, []);
  assert.doesNotMatch(hasilGagal.pesan ?? '', /rahasia internal/);

  const rusak = buatHostInventarisAplikasi({ baca: async () => ({
    berhasil: true,
    aplikasi: [
      { id: 'linux.editor', nama: 'Editor', versi: '1', ukuranByte: null, sumber: 'dpkg', status: 'tidak-diketahui', izin: [] },
      { id: 'linux.editor', nama: 'Editor Duplikat', versi: '1', ukuranByte: null, sumber: 'dpkg', status: 'tidak-diketahui', izin: [] },
    ],
  }) });
  const hasilRusak = await rusak.aplikasi.listar();
  assert.equal(hasilRusak.berhasil, false);
  assert.deepEqual(hasilRusak.aplikasi, []);

  const kosong = buatHostInventarisAplikasi({ baca: async () => ({
    berhasil: false, aplikasi: [], pesan: 'Katalog paket tidak tersedia.',
  }) });
  assert.equal((await kosong.aplikasi.listar()).pesan, 'Katalog paket tidak tersedia.');

  console.log('Fase 379: seluruh pemeriksaan jembatan inventaris host lulus.');
}
void utama();
