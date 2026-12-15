/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Uji Fase 447 — pemulihan koneksi WebSocket dan penerbitan tiket ulang.
 */
import { PengelolaPemulihanWebSocket, type KoneksiWebSocketDapatDipantau, type JadwalkanSambungUlangWebSocket } from '../../src/realtime/websocket/websocketReconnectManager';

function pastikan(k: unknown, pesan: string): asserts k { if (!k) throw new Error(pesan); }
function sama(a: unknown, b: unknown, pesan: string) { pastikan(a === b, `${pesan}: aktual=${String(a)}, harapan=${String(b)}`); }
async function mikro() { await Promise.resolve(); await Promise.resolve(); await Promise.resolve(); await Promise.resolve(); }
function penjadwalPalsu() {
  let tugas: (() => void) | undefined;
  let jeda = 0;
  let dibatalkan = 0;
  const jadwalkan: JadwalkanSambungUlangWebSocket = (fn, ms) => {
    tugas = fn; jeda = ms;
    return () => { dibatalkan++; tugas = undefined; };
  };
  return { jadwalkan, jalankan: () => { const fn = tugas; tugas = undefined; pastikan(fn, 'jadwal tersedia'); fn(); },
    ada: () => !!tugas, jeda: () => jeda, dibatalkan: () => dibatalkan };
}
class SoketPalsu implements KoneksiWebSocketDapatDipantau {
  private penangan?: (kode: number, alasan?: string) => void;
  ditutup = 0;
  saatTutup(fn: (kode: number, alasan?: string) => void) { this.penangan = fn; return () => { this.penangan = undefined; }; }
  tutup() { this.ditutup++; }
  putus(kode: number, alasan = 'uji') { this.penangan?.(kode, alasan); }
}
let jumlah = 0;
async function uji(nama: string, fn: () => Promise<void>) { await fn(); jumlah++; console.log(`[LULUS] ${nama}`); }

await uji('server restart memicu tiket baru pada sambung ulang', async () => {
  const timer = penjadwalPalsu(); const soket: SoketPalsu[] = []; const tiket: string[] = [];
  const pemulih = new PengelolaPemulihanWebSocket({
    terbitkanTiket: async () => { const t = `tiket-segar-${tiket.length + 1}`; tiket.push(t); return { tiket: t, kedaluwarsaPada: Date.now() + 60_000 }; },
    bukaKoneksi: async t => { sama(t, tiket[tiket.length - 1], 'tiket terbaru dipakai'); const s = new SoketPalsu(); soket.push(s); return s; },
    jadwalkan: timer.jadwalkan, jitter: 0, jedaAwalMs: 100, acak: () => 0.5,
  });
  pemulih.mulai(); await mikro(); sama(tiket.length, 1, 'tiket awal diterbitkan');
  soket[0].putus(1006, 'server restart'); pastikan(timer.ada(), 'reconnect dijadwalkan');
  sama(timer.jeda(), 100, 'jeda awal sesuai kebijakan');
  timer.jalankan(); await mikro();
  sama(tiket.length, 2, 'tiket baru diterbitkan setelah restart'); sama(soket.length, 2, 'koneksi kedua dibuat');
  pemulih.hentikan();
});
await uji('kode autentikasi dicabut menghentikan retry', async () => {
  const timer = penjadwalPalsu(); let soket!: SoketPalsu;
  const pemulih = new PengelolaPemulihanWebSocket({
    terbitkanTiket: async () => ({ tiket: 'tiket-autentik', kedaluwarsaPada: Date.now() + 60_000 }),
    bukaKoneksi: async () => (soket = new SoketPalsu()),
    jadwalkan: timer.jadwalkan, jitter: 0,
  });
  pemulih.mulai(); await mikro(); soket.putus(4001);
  pastikan(!pemulih.apakahAktif(), 'pemulihan berhenti untuk sesi dicabut');
  pastikan(!timer.ada(), 'tidak ada retry');
});
await uji('kegagalan penerbitan tiket dicoba ulang dengan backoff', async () => {
  const timer = penjadwalPalsu(); let terbit = 0; let sambung = 0;
  const pemulih = new PengelolaPemulihanWebSocket({
    terbitkanTiket: async () => { terbit++; if (terbit === 1) throw new Error('auth store offline'); return { tiket: 'tiket-pulih', kedaluwarsaPada: Date.now() + 60_000 }; },
    bukaKoneksi: async () => { sambung++; return new SoketPalsu(); },
    jadwalkan: timer.jadwalkan, jitter: 0, jedaAwalMs: 200, acak: () => 0,
  });
  pemulih.mulai(); await mikro(); sama(terbit, 1, 'percobaan tiket pertama');
  sama(timer.jeda(), 200, 'jeda pertama'); timer.jalankan(); await mikro();
  sama(terbit, 2, 'penerbitan tiket diulang'); sama(sambung, 1, 'koneksi dibuka setelah tiket pulih');
  pemulih.hentikan();
});
await uji('backoff eksponensial dibatasi dan jumlah retry terbatas', async () => {
  const timer = penjadwalPalsu(); let terbit = 0;
  const pemulih = new PengelolaPemulihanWebSocket({
    terbitkanTiket: async () => { terbit++; throw new Error('offline'); },
    bukaKoneksi: async () => new SoketPalsu(),
    jadwalkan: timer.jadwalkan, jitter: 0, jedaAwalMs: 100, jedaMaksimumMs: 250, maksimumPercobaan: 3, acak: () => 0,
  });
  pemulih.mulai(); await mikro(); sama(timer.jeda(), 100, 'backoff tahap satu');
  timer.jalankan(); await mikro(); sama(timer.jeda(), 200, 'backoff tahap dua');
  timer.jalankan(); await mikro(); sama(timer.jeda(), 250, 'backoff dibatasi');
  timer.jalankan(); await mikro(); pastikan(!pemulih.apakahAktif(), 'berhenti setelah maksimum retry');
  sama(terbit, 4, 'satu penerbitan awal dan tiga retry');
});
await uji('hentikan membatalkan jadwal dan menutup koneksi aktif', async () => {
  const timer = penjadwalPalsu(); let soket!: SoketPalsu;
  const pemulih = new PengelolaPemulihanWebSocket({
    terbitkanTiket: async () => ({ tiket: 'tiket-stop', kedaluwarsaPada: Date.now() + 60_000 }),
    bukaKoneksi: async () => (soket = new SoketPalsu()),
    jadwalkan: timer.jadwalkan, jitter: 0,
  });
  pemulih.mulai(); await mikro(); pemulih.hentikan(); sama(soket.ditutup, 1, 'soket aktif ditutup');
  pastikan(!pemulih.apakahAktif(), 'status berhenti');
});
await uji('jeda maksimum dan jitter tervalidasi', async () => {
  let gagal = false;
  try {
    new PengelolaPemulihanWebSocket({
      terbitkanTiket: async () => ({ tiket: 'x', kedaluwarsaPada: Date.now() + 1000 }),
      bukaKoneksi: async () => new SoketPalsu(), jitter: 1.5,
    });
  } catch { gagal = true; }
  pastikan(gagal, 'jitter di luar rentang ditolak');
});

await uji('mulai ulang saat permintaan tiket lama masih tertunda tetap tersambung', async () => {
  let lepaskan!: (t: { tiket: string; kedaluwarsaPada: number }) => void;
  let panggilan = 0; let koneksi = 0;
  const pemulih = new PengelolaPemulihanWebSocket({
    terbitkanTiket: () => {
      panggilan++;
      if (panggilan === 1) return new Promise(resolve => { lepaskan = resolve; });
      return Promise.resolve({ tiket: 'tiket-generasi-baru', kedaluwarsaPada: Date.now() + 60_000 });
    },
    bukaKoneksi: async () => { koneksi++; return new SoketPalsu(); },
    jitter: 0,
  });
  pemulih.mulai(); pemulih.hentikan(); pemulih.mulai();
  lepaskan({ tiket: 'tiket-generasi-lama', kedaluwarsaPada: Date.now() + 60_000 });
  await mikro(); await mikro();
  sama(panggilan, 2, 'generasi terbaru meminta tiket sendiri');
  sama(koneksi, 1, 'koneksi generasi terbaru berhasil dibuat');
  pemulih.hentikan();
});

console.log(`Fase 447: ${jumlah}/7 pengujian lulus.`);
