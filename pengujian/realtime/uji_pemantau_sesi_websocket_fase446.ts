/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji unit Fase 446 — pemantauan sesi WebSocket berkala.
 */
import { PemantauSesiWebSocket, type JadwalkanPemeriksaanSesi } from '../../src/realtime/websocket/websocketSessionMonitor';
import type { ProfilPenggunaWS } from '../../src/realtime/types';

import * as http from 'node:http';
import { WebSocket } from 'ws';
import { ServerWebSocketNUSANTARA } from '../../src/realtime/websocket/websocketServer';

const profil: ProfilPenggunaWS = { idPengguna: 'pengguna-uji', peran: 'pengguna', metadata: { idSesi: 'sesi-uji' } };
let total = 0;
function pastikan(k: unknown, pesan: string): asserts k { if (!k) throw new Error(pesan); }
function sama(a: unknown, b: unknown, pesan: string) { pastikan(a === b, `${pesan}: aktual=${String(a)}, harapan=${String(b)}`); }

function penjadwalPalsu() {
  let tugas: (() => void) | undefined;
  let dibatalkan = 0;
  const jadwalkan: JadwalkanPemeriksaanSesi = (fn, jeda) => {
    sama(jeda, 25, 'interval harus diteruskan');
    tugas = fn;
    return () => { dibatalkan++; tugas = undefined; };
  };
  return { jadwalkan, jalankan: () => { const fn = tugas; tugas = undefined; pastikan(fn, 'jadwal pemeriksaan tersedia'); fn(); }, ada: () => !!tugas, dibatalkan: () => dibatalkan };
}
async function jedaMikro() { await Promise.resolve(); await Promise.resolve(); await Promise.resolve(); }

async function uji(nama: string, fn: () => Promise<void>) {
  await fn(); total++; console.log(`[LULUS] ${nama}`);
}

await uji('sesi aktif dijadwalkan ulang setelah pemeriksaan berhasil', async () => {
  const timer = penjadwalPalsu(); let periksa = 0; let putus = 0;
  const monitor = new PemantauSesiWebSocket({ profil, tajuk: {}, intervalMs: 25, jadwalkan: timer.jadwalkan,
    pemeriksa: () => { periksa++; return true; }, putus: () => putus++ });
  monitor.mulai(); pastikan(timer.ada(), 'pemeriksaan awal dijadwalkan');
  timer.jalankan(); await jedaMikro();
  sama(periksa, 1, 'pemeriksa dipanggil sekali'); sama(putus, 0, 'sesi aktif tidak diputus');
  pastikan(timer.ada(), 'pemeriksaan berikutnya dijadwalkan');
});
await uji('sesi dicabut memutus koneksi dan menghentikan jadwal', async () => {
  const timer = penjadwalPalsu(); let putus = 0;
  const monitor = new PemantauSesiWebSocket({ profil, tajuk: {}, intervalMs: 25, jadwalkan: timer.jadwalkan,
    pemeriksa: () => false, putus: () => putus++ });
  monitor.mulai(); timer.jalankan(); await jedaMikro();
  sama(putus, 1, 'koneksi diputus sekali'); pastikan(!timer.ada(), 'tidak ada jadwal lanjutan');
});
await uji('galat pemeriksa diperlakukan fail-closed', async () => {
  const timer = penjadwalPalsu(); let putus = 0;
  const monitor = new PemantauSesiWebSocket({ profil, tajuk: {}, intervalMs: 25, jadwalkan: timer.jadwalkan,
    pemeriksa: () => { throw new Error('store offline'); }, putus: () => putus++ });
  monitor.mulai(); timer.jalankan(); await jedaMikro(); sama(putus, 1, 'galat memutus koneksi');
});
await uji('pemeriksaan asinkron tidak tumpang tindih', async () => {
  const timer = penjadwalPalsu(); let selesai!: (v: boolean) => void; let panggilan = 0;
  const monitor = new PemantauSesiWebSocket({ profil, tajuk: {}, intervalMs: 25, jadwalkan: timer.jadwalkan,
    pemeriksa: () => { panggilan++; return new Promise<boolean>(r => { selesai = r; }); }, putus: () => {} });
  monitor.mulai(); timer.jalankan(); sama(panggilan, 1, 'hanya satu pemeriksaan berjalan');
  selesai(true); await jedaMikro(); sama(panggilan, 1, 'tidak ada pemeriksaan kedua sebelum jadwal');
  pastikan(timer.ada(), 'jadwal baru setelah pemeriksaan selesai');
});
await uji('penutupan soket membatalkan pemeriksaan tertunda', async () => {
  const timer = penjadwalPalsu(); let panggilan = 0;
  const monitor = new PemantauSesiWebSocket({ profil, tajuk: {}, intervalMs: 25, jadwalkan: timer.jadwalkan,
    pemeriksa: () => { panggilan++; return true; }, putus: () => {} });
  const stop = monitor.mulai(); stop(); pastikan(!timer.ada(), 'timer dibatalkan');
  sama(timer.dibatalkan(), 1, 'pembatalan dipanggil'); sama(panggilan, 0, 'pemeriksa tidak dipanggil');
});
await uji('interval nol menonaktifkan pemantauan tanpa timer', async () => {
  const timer = penjadwalPalsu(); let panggilan = 0;
  const monitor = new PemantauSesiWebSocket({ profil, tajuk: {}, intervalMs: 0, jadwalkan: timer.jadwalkan,
    pemeriksa: () => { panggilan++; return true; }, putus: () => {} });
  monitor.mulai(); pastikan(!timer.ada(), 'tidak menjadwalkan timer'); sama(panggilan, 0, 'pemeriksa tidak berjalan');
});

await uji('server WebSocket memutus koneksi saat sesi utama dicabut', async () => {
  const httpServer = http.createServer();
  let sesiAktif = true;
  const server = new ServerWebSocketNUSANTARA({
    otentikasiWajib: true,
    autentikator: () => profil,
    pemeriksaSesiAktif: () => sesiAktif,
    intervalVerifikasiSesiAktifMs: 15,
  });
  server.pasangKeServerHTTP(httpServer);
  await new Promise<void>(resolve => httpServer.listen(0, '127.0.0.1', resolve));
  const alamat = httpServer.address() as import('node:net').AddressInfo;
  try {
    const klien = new WebSocket(`ws://127.0.0.1:${alamat.port}`, ['nusantara-auth.tiket-integrasi-fase446-123456', 'nusantara-app-v1']);
    await new Promise<void>((resolve, reject) => {
      klien.once('open', () => { sesiAktif = false; });
      klien.once('close', (kode) => {
        try { sama(kode, 4001, 'server menutup dengan kode sesi dicabut'); resolve(); }
        catch (err) { reject(err); }
      });
      klien.once('error', reject);
      setTimeout(() => reject(new Error('server tidak memutus sesi yang dicabut')), 1500).unref();
    });
  } finally {
    await server.tutup();
    await new Promise<void>(resolve => httpServer.close(() => resolve()));
  }
});

console.log(`Fase 446: ${total}/7 pengujian lulus.`);
