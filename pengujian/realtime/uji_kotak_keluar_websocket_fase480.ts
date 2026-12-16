/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 480. */
import assert from 'node:assert/strict';
import {
  KotakKeluarPesanWebSocket,
  type PesanTertundaWebSocket,
  type PenyimpananPesanTertundaWebSocket,
} from '../../src/realtime/websocket/websocketClientOutbox';

class PenyimpananUji implements PenyimpananPesanTertundaWebSocket {
  private readonly data = new Map<string, PesanTertundaWebSocket>();
  async simpan(p: PesanTertundaWebSocket): Promise<void> {
    this.data.set(p.identitasPengguna + '|' + p.idPesan, { ...p });
  }
  async daftar(id: string): Promise<PesanTertundaWebSocket[]> {
    return [...this.data.values()].filter(p => p.identitasPengguna === id).map(p => ({ ...p }));
  }
  async hapus(id: string, pesan: string): Promise<boolean> {
    return this.data.delete(id + '|' + pesan);
  }
}

const penyimpanan = new PenyimpananUji();
let urutanId = 0;
const klien = new KotakKeluarPesanWebSocket({
  penyimpanan,
  buatIdPesan: () => 'pesan-stabil-' + (++urutanId),
  sekarang: () => 1_800_000_000_000,
});

const awal = await klien.masukkan({
  identitasPengguna: 'pengguna-a',
  acara: 'pesan_baru',
  ruang: 'ruang-obrolan',
  data: { teks: 'halo' },
});
assert.equal(awal.idPesan, 'pesan-stabil-1');
assert.equal(await klien.jumlahTertunda('pengguna-a'), 1);

// Simulasi reload: instans baru membaca penyimpanan yang sama, bukan membuat ID baru.
const klienSetelahMuatUlang = new KotakKeluarPesanWebSocket({
  penyimpanan,
  buatIdPesan: () => 'pesan-baru-tidak-boleh-dibuat',
});
const idTerkirim: string[] = [];
const kirimPertama = await klienSetelahMuatUlang.kirimTertunda('pengguna-a', async p => {
  idTerkirim.push(p.idPesan);
});
assert.deepEqual(kirimPertama, { dikirim: 1, gagal: 0 });
assert.deepEqual(idTerkirim, ['pesan-stabil-1']);
assert.equal(await klienSetelahMuatUlang.jumlahTertunda('pengguna-a'), 1,
  'pengiriman frame saja bukan ACK dan tidak boleh menghapus outbox');

// ACK dari ID lain tidak boleh menghapus pesan pending.
assert.equal(await klienSetelahMuatUlang.tanganiPengakuan('pengguna-a', {
  acara: 'pesan_diakui', idPesan: 'pesan-lain', status: 'diterima',
}), false);
assert.equal(await klienSetelahMuatUlang.tanganiPengakuan('pengguna-a', {
  acara: 'pesan_diakui', idPesan: 'pesan-stabil-1', status: 'sedang_diproses',
}), false);
assert.equal(await klienSetelahMuatUlang.tanganiPengakuan('pengguna-a', {
  acara: 'pesan_diakui', idPesan: 'pesan-stabil-1', status: 'hasil_tidak_dapat_dikonfirmasi',
}), false);
assert.equal(await klienSetelahMuatUlang.jumlahTertunda('pengguna-a'), 1);

// Retry berikutnya tetap memakai ID stabil; ACK duplikat berarti server sudah menyelesaikan.
const retryIds: string[] = [];
await klienSetelahMuatUlang.kirimTertunda('pengguna-a', async p => { retryIds.push(p.idPesan); });
assert.deepEqual(retryIds, ['pesan-stabil-1']);
assert.equal(await klienSetelahMuatUlang.tanganiPengakuan('pengguna-a', {
  acara: 'pesan_diakui', idPesan: 'pesan-stabil-1', status: 'duplikat',
}), true);
assert.equal(await klienSetelahMuatUlang.jumlahTertunda('pengguna-a'), 0);

// ACK final diterima menghapus; identitas pengguna lain tidak dapat membaca pesan.
const pesanB = await klienSetelahMuatUlang.masukkan({
  identitasPengguna: 'pengguna-b', acara: 'pesan_baru', ruang: 'ruang-obrolan', data: { teks: 'privat' },
});
assert.equal(await klienSetelahMuatUlang.jumlahTertunda('pengguna-a'), 0);
assert.equal(await klienSetelahMuatUlang.jumlahTertunda('pengguna-b'), 1);
assert.equal(await klienSetelahMuatUlang.tanganiPengakuan('pengguna-a', {
  acara: 'pesan_diakui', idPesan: pesanB.idPesan, status: 'diterima',
}), false);
assert.equal(await klienSetelahMuatUlang.tanganiPengakuan('pengguna-b', {
  acara: 'pesan_diakui', idPesan: pesanB.idPesan, status: 'diterima',
}), true);

// Kegagalan transport tidak menghapus item dan dapat dicoba lagi.
const gagal = await klienSetelahMuatUlang.masukkan({
  identitasPengguna: 'pengguna-a', acara: 'pesan_baru', ruang: 'ruang-obrolan', data: { teks: 'ulang' },
});
const hasilGagal = await klienSetelahMuatUlang.kirimTertunda('pengguna-a', async p => {
  if (p.idPesan === gagal.idPesan) throw new Error('jaringan putus');
});
assert.equal(hasilGagal.gagal, 1);
assert.equal(await klienSetelahMuatUlang.jumlahTertunda('pengguna-a'), 1);
console.log('Fase 480: 10 pemeriksaan outbox klien WebSocket lulus.');
