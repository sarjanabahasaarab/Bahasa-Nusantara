import assert from 'node:assert/strict';
import { buatHostAPIv1 } from '../../src/host/host-api-v1';
import { pasangHostAPIv1, verifikasiHostAPIv1 } from '../../src/host/pasang-host-api-v1';

async function utama(): Promise<void> {
  const api = buatHostAPIv1({ aplikasi: { baca: async () => ({ berhasil: true, aplikasi: [] }) } });
  const target: Record<string, unknown> = {};
  const hasil = pasangHostAPIv1(target, api);
  assert.equal(hasil.berhasil, true);
  assert.equal(verifikasiHostAPIv1(target, api), true);
  assert.equal((target.nusantaraNative as typeof api).versiApi, 1);

  const descriptor = Object.getOwnPropertyDescriptor(target, 'nusantaraNative');
  assert.equal(descriptor?.writable, false);
  assert.equal(descriptor?.configurable, false);
  assert.equal(descriptor?.enumerable, true);

  assert.equal(pasangHostAPIv1(target, api).berhasil, false, 'pemasangan kedua harus ditolak');
  assert.equal(pasangHostAPIv1({ nusantaraNative: null }, api).berhasil, false, 'properti lama tidak boleh ditimpa');
  assert.equal(pasangHostAPIv1({}, { ...api, versiApi: 2 } as never).berhasil, false, 'versi salah harus ditolak');
  assert.equal(verifikasiHostAPIv1({}, api), false);

  const targetBekukan = Object.freeze({});
  assert.deepEqual(pasangHostAPIv1(targetBekukan, api), { berhasil: false, alasan: 'pemasangan_gagal' });

  const hasilDaftar = await (target.nusantaraNative as typeof api).aplikasi.listar();
  assert.deepEqual(hasilDaftar, { berhasil: true, aplikasi: [] });
  console.log('Fase 382: seluruh pengujian bootstrap Host API v1 lulus.');
}

utama().catch((error) => {
  console.error(error);
  process.exitCode = 1;
});
