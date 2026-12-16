/** @license SPDX-License-Identifier: Apache-2.0 */
import assert from 'node:assert/strict';
import { PengelolaLifecycleMobile } from '../../src/mobile/core/lifecycle';
import { AplikasiMobile } from '../../src/mobile/core/application';
import { StatusLifecycleMobile as S } from '../../src/mobile/types';

async function main(): Promise<void> {
  const lc = new PengelolaLifecycleMobile();
  await assert.rejects(lc.transisiKe(S.AKTIF), /tidak diizinkan/);
  assert.equal(lc.getStatus(), S.DIBUAT);
  const urutan: string[] = [];
  const lepas = lc.pasangPendengar(async (baru, lama) => {
    urutan.push(`${lama}->${baru}:mulai`);
    await Promise.resolve();
    urutan.push(`${lama}->${baru}:selesai`);
  });
  await Promise.all([lc.transisiKe(S.MEMULAI), lc.transisiKe(S.AKTIF), lc.transisiKe(S.JEDA)]);
  assert.equal(lc.getStatus(), S.JEDA);
  assert.deepEqual(lc.getRiwayat().map(x => x.ke), [S.MEMULAI, S.AKTIF, S.JEDA]);
  assert.deepEqual(urutan, [
    'DIBUAT->MEMULAI:mulai', 'DIBUAT->MEMULAI:selesai',
    'MEMULAI->AKTIF:mulai', 'MEMULAI->AKTIF:selesai',
    'AKTIF->JEDA:mulai', 'AKTIF->JEDA:selesai',
  ]);
  lepas();
  await lc.transisiKe(S.RESUME);
  await lc.transisiKe(S.AKTIF);
  await lc.transisiKe(S.BERHENTI);
  await lc.transisiKe(S.DIHANCURKAN);
  await assert.rejects(lc.transisiKe(S.AKTIF), /tidak diizinkan/);
  assert.equal(lc.getStatus(), S.DIHANCURKAN);
  const app = new AplikasiMobile({ nama: 'Uji Penghancuran Mobile', id: 'id.nusantara.uji_penghancuran', versi: '1.0.0', nomorBuild: 1 });
  await app.jalankan();
  const appKedua = new AplikasiMobile({ nama: 'Uji Aplikasi Kedua', id: 'id.nusantara.uji_kedua', versi: '1.0.0', nomorBuild: 1 });
  await appKedua.jalankan();
  assert.equal(app.getStatus(), S.AKTIF, 'Lifecycle aplikasi pertama tidak boleh berubah saat aplikasi kedua dibuat');
  assert.equal(appKedua.getStatus(), S.AKTIF);
  await app.hancurkan();
  assert.equal(app.getStatus(), S.DIHANCURKAN);
  assert.equal(appKedua.getStatus(), S.AKTIF, 'Penghancuran aplikasi pertama tidak boleh menghapus konteks aplikasi kedua');
  await app.hancurkan();
  assert.equal(app.getStatus(), S.DIHANCURKAN);
  await appKedua.hancurkan();
  assert.equal(appKedua.getStatus(), S.DIHANCURKAN);
  console.log('HASIL PENGUJIAN REGRESI LIFECYCLE PHASE 37: 6/6 LULUS');
}
main().catch(err => { console.error(err); process.exitCode = 1; });
