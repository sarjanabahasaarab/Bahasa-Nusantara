/** @license SPDX-License-Identifier: Apache-2.0 — Uji Fase 481. */
import assert from 'node:assert/strict';
import {
  KotakKeluarPesanWebSocket,
  type PesanTertundaWebSocket,
  type PenyimpananPesanTertundaWebSocket,
} from '../../src/realtime/websocket/websocketClientOutbox';
import {
  PenghubungOutboxTransportWebSocket,
  type TransportOutboxWebSocket,
} from '../../src/realtime/websocket/websocketClientOutboxTransport';

class PenyimpananMemori implements PenyimpananPesanTertundaWebSocket {
  private readonly catatan = new Map<string, PesanTertundaWebSocket>();
  async simpan(p: PesanTertundaWebSocket): Promise<void> {
    this.catatan.set(p.identitasPengguna + '|' + p.idPesan, { ...p });
  }
  async daftar(id: string): Promise<PesanTertundaWebSocket[]> {
    return [...this.catatan.values()].filter(p => p.identitasPengguna === id).map(p => ({ ...p }));
  }
  async hapus(id: string, idPesan: string): Promise<boolean> {
    return this.catatan.delete(id + '|' + idPesan);
  }
}

class TransportPalsu implements TransportOutboxWebSocket {
  terbuka = true;
  readonly terkirim: string[] = [];
  private readonly pesan = new Set<(frame: string) => void>();
  private readonly tutup = new Set<() => void>();
  siap(): boolean { return this.terbuka; }
  kirim(frame: string): void {
    if (!this.terbuka) throw new Error('transport tertutup');
    this.terkirim.push(frame);
  }
  saatPesan(fn: (frame: string) => void): () => void {
    this.pesan.add(fn); return () => this.pesan.delete(fn);
  }
  saatTutup(fn: () => void): () => void {
    this.tutup.add(fn); return () => this.tutup.delete(fn);
  }
  terima(frame: unknown): void {
    for (const fn of this.pesan) fn(JSON.stringify(frame));
  }
  putus(): void {
    this.terbuka = false;
    for (const fn of [...this.tutup]) fn();
  }
}

const simpan = new PenyimpananMemori();
let id = 0;
const outbox = new KotakKeluarPesanWebSocket({
  penyimpanan: simpan,
  buatIdPesan: () => 'fase481-' + (++id),
});
const penghubung = new PenghubungOutboxTransportWebSocket(outbox);
const transportA = new TransportPalsu();
penghubung.pasang('akun-1', transportA);
await penghubung.flush();

const hasil = await penghubung.kirimBaru({
  identitasPengguna: 'akun-1',
  acara: 'pesan_baru',
  ruang: 'ruang-utama',
  data: { teks: 'uji integrasi' },
});
assert.equal(hasil.pesan.idPesan, 'fase481-1');
assert.equal(transportA.terkirim.length, 1);
const frameAwal = JSON.parse(transportA.terkirim[0]);
assert.deepEqual(frameAwal, {
  tipe: 'event',
  idPesan: 'fase481-1',
  acara: 'pesan_baru',
  ruang: 'ruang-utama',
  data: { teks: 'uji integrasi' },
});
assert.equal(await outbox.jumlahTertunda('akun-1'), 1,
  'frame terkirim belum berarti server sudah mengakui');

// Putus sebelum ACK: antrean tetap ada, listener lama dilepas.
transportA.putus();
assert.equal(await outbox.jumlahTertunda('akun-1'), 1);

// Reconnect memasang transport baru dan mengirim ulang ID serta payload yang sama.
const transportB = new TransportPalsu();
penghubung.pasang('akun-1', transportB);
// pasang() sudah menjadwalkan flush otomatis; tunggu satu giliran event loop
// agar uji tidak meminta flush kedua dan memicu pengiriman ulang bersamaan.
await new Promise(resolve => setTimeout(resolve, 0));
assert.equal(transportB.terkirim.length, 1);
const frameUlang = JSON.parse(transportB.terkirim[0]);
assert.equal(frameUlang.idPesan, frameAwal.idPesan);
assert.deepEqual(frameUlang.data, frameAwal.data);

// ACK dengan ID asing tidak menghapus pesan.
transportB.terima({ tipe: 'sistem', acara: 'pesan_diakui', status: 'diterima', idPesan: 'asing' });
await Promise.resolve();
assert.equal(await outbox.jumlahTertunda('akun-1'), 1);

// ACK status belum final tetap mempertahankan pesan.
transportB.terima({
  tipe: 'sistem', acara: 'pesan_diakui',
  status: 'hasil_tidak_dapat_dikonfirmasi', idPesan: 'fase481-1',
});
await new Promise(resolve => setTimeout(resolve, 0));
assert.equal(await outbox.jumlahTertunda('akun-1'), 1);

// ACK duplikat final dari server menghapus tepat item yang diakui.
transportB.terima({
  tipe: 'sistem', acara: 'pesan_diakui',
  status: 'duplikat', idPesan: 'fase481-1',
});
await new Promise(resolve => setTimeout(resolve, 0));
assert.equal(await outbox.jumlahTertunda('akun-1'), 0);

// Sesi akun berbeda tidak boleh mengirim antrean akun sebelumnya.
const pendingAkun1 = await outbox.masukkan({
  identitasPengguna: 'akun-1', acara: 'pesan_baru', ruang: 'pribadi', data: { teks: 'rahasia' },
});
penghubung.lepasTransport();
const transportAkun2 = new TransportPalsu();
penghubung.pasang('akun-2', transportAkun2);
await penghubung.flush();
assert.equal(transportAkun2.terkirim.length, 0);
assert.equal(await outbox.jumlahTertunda('akun-1'), 1);
assert.ok(pendingAkun1.idPesan);
penghubung.lepasTransport();

console.log('Fase 481: 9 pemeriksaan integrasi outbox dan transport WebSocket lulus.');
