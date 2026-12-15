import assert from 'node:assert/strict';
import { buatHostAPIv1 } from '../../src/host/host-api-v1';

async function utama() {
  let dipanggil = 0;
  const pengaturan = Object.freeze({ baca: async () => 'aman' });
  const nas = Object.freeze({ status: async () => ({ tersedia: false }) });
  const host = buatHostAPIv1({
    aplikasi: {
      baca: async () => {
        dipanggil += 1;
        return { berhasil: true, aplikasi: [{
          id: 'linux.editor-nusantara', nama: 'Editor NUSANTARA', versi: '1.0.0',
          ukuranByte: null, sumber: 'dpkg', status: 'tidak-diketahui', izin: [],
        }] };
      },
    },
    pengaturan,
    nas,
  });

  assert.equal(host.versiApi, 1);
  assert.equal(host.pengaturan, pengaturan);
  assert.equal(host.nas, nas);
  assert.equal(Object.isFrozen(host), true);
  assert.equal(Object.isFrozen(host.aplikasi), true);
  const hasil = await host.aplikasi.listar();
  assert.equal(hasil.berhasil, true);
  assert.equal(hasil.aplikasi[0].id, 'linux.editor-nusantara');
  assert.equal(dipanggil, 1);

  const minimal = buatHostAPIv1({ aplikasi: { baca: async () => ({ berhasil: false, aplikasi: [] }) } });
  assert.equal(minimal.versiApi, 1);
  assert.equal('pengaturan' in minimal, false);
  assert.equal('nas' in minimal, false);
  assert.equal((await minimal.aplikasi.listar()).berhasil, false);

  console.log('Fase 380: komposisi Host API v1 lulus.');
}
void utama();
