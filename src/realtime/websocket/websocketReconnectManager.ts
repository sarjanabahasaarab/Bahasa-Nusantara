/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 447 — pemulihan koneksi setelah server restart/gangguan jaringan.
 *
 * Tiket WebSocket bersifat sekali pakai. Setiap percobaan sambung ulang wajib
 * meminta tiket baru dari sesi autentikasi utama; tiket lama tidak pernah dipakai ulang.
 */
export interface TiketSambungUlangWebSocket {
  tiket: string;
  kedaluwarsaPada: number;
}

export interface KoneksiWebSocketDapatDipantau {
  /** Dipanggil setelah koneksi benar-benar terbuka. */
  saatTutup(penangan: (kode: number, alasan?: string) => void): () => void;
  tutup(): void;
}

export type JadwalkanSambungUlangWebSocket = (tugas: () => void, jedaMs: number) => () => void;

export interface OpsiPemulihanWebSocket {
  terbitkanTiket: () => Promise<TiketSambungUlangWebSocket>;
  bukaKoneksi: (tiket: string) => Promise<KoneksiWebSocketDapatDipantau>;
  jedaAwalMs?: number;
  jedaMaksimumMs?: number;
  maksimumPercobaan?: number;
  /** Jitter 0..1; default 0.2 untuk menghindari reconnect serentak. */
  jitter?: number;
  acak?: () => number;
  jadwalkan?: JadwalkanSambungUlangWebSocket;
  saatStatus?: (status: 'menghubungkan' | 'tersambung' | 'menunggu' | 'perlu-login' | 'gagal' | 'berhenti', percobaan: number) => void;
}

const jadwalkanTimer: JadwalkanSambungUlangWebSocket = (tugas, jedaMs) => {
  const timer = setTimeout(tugas, jedaMs);
  timer.unref?.();
  return () => clearTimeout(timer);
};

/**
 * Pengelola reconnect untuk server restart, putus jaringan, dan gangguan
 * penerbitan tiket. Kode 4001/1008 menghentikan retry karena autentikasi perlu
 * diperbarui oleh pengguna. Kesalahan sementara memakai exponential backoff.
 */
export class PengelolaPemulihanWebSocket {
  private readonly opsi: Required<Pick<OpsiPemulihanWebSocket, 'jedaAwalMs' | 'jedaMaksimumMs' | 'maksimumPercobaan' | 'jitter'>> & OpsiPemulihanWebSocket;
  private readonly jadwalkan: JadwalkanSambungUlangWebSocket;
  private aktif = false;
  private berjalan = false;
  private percobaan = 0;
  private generasi = 0;
  private batalkanJadwal?: () => void;
  private berhentiMendengar?: () => void;
  private koneksi?: KoneksiWebSocketDapatDipantau;

  constructor(opsi: OpsiPemulihanWebSocket) {
    if (typeof opsi?.terbitkanTiket !== 'function' || typeof opsi?.bukaKoneksi !== 'function') {
      throw new TypeError('Penerbit tiket dan pembuka koneksi wajib disediakan.');
    }
    const jedaAwalMs = opsi.jedaAwalMs ?? 500;
    const jedaMaksimumMs = opsi.jedaMaksimumMs ?? 30_000;
    const maksimumPercobaan = opsi.maksimumPercobaan ?? 8;
    const jitter = opsi.jitter ?? 0.2;
    if (!Number.isSafeInteger(jedaAwalMs) || jedaAwalMs < 1 ||
        !Number.isSafeInteger(jedaMaksimumMs) || jedaMaksimumMs < jedaAwalMs ||
        !Number.isSafeInteger(maksimumPercobaan) || maksimumPercobaan < 1 ||
        !Number.isFinite(jitter) || jitter < 0 || jitter > 1) {
      throw new RangeError('Kebijakan jeda, jumlah percobaan, atau jitter tidak valid.');
    }
    this.opsi = { ...opsi, jedaAwalMs, jedaMaksimumMs, maksimumPercobaan, jitter };
    this.jadwalkan = opsi.jadwalkan || jadwalkanTimer;
  }

  public mulai(): void {
    if (this.aktif) return;
    this.aktif = true;
    this.percobaan = 0;
    this.generasi++;
    void this.hubungkan(this.generasi);
  }

  public hentikan(): void {
    if (!this.aktif && !this.berjalan) return;
    this.aktif = false;
    this.generasi++;
    this.batalkanJadwal?.();
    this.batalkanJadwal = undefined;
    this.berhentiMendengar?.();
    this.berhentiMendengar = undefined;
    const koneksi = this.koneksi;
    this.koneksi = undefined;
    this.berjalan = false;
    try { koneksi?.tutup(); } catch { /* koneksi mungkin sudah ditutup */ }
    this.ubahStatus('berhenti');
  }

  public apakahAktif(): boolean { return this.aktif; }
  public jumlahPercobaan(): number { return this.percobaan; }

  private ubahStatus(status: Parameters<NonNullable<OpsiPemulihanWebSocket['saatStatus']>>[0]): void {
    try { this.opsi.saatStatus?.(status, this.percobaan); } catch { /* callback UI tidak boleh merusak pemulihan */ }
  }

  private async hubungkan(generasi: number): Promise<void> {
    if (!this.aktif || generasi !== this.generasi || this.berjalan) return;
    this.berjalan = true;
    this.ubahStatus('menghubungkan');
    try {
      // Tiket baru diminta untuk setiap handshake, termasuk setelah server restart.
      const tiket = await this.opsi.terbitkanTiket();
      if (!tiket || typeof tiket.tiket !== 'string' || !tiket.tiket ||
          !Number.isFinite(tiket.kedaluwarsaPada) || tiket.kedaluwarsaPada <= Date.now()) {
        throw new Error('Penerbit mengembalikan tiket WebSocket yang tidak valid atau kedaluwarsa.');
      }
      if (!this.aktif || generasi !== this.generasi) return;
      const koneksi = await this.opsi.bukaKoneksi(tiket.tiket);
      if (!this.aktif || generasi !== this.generasi) {
        try { koneksi.tutup(); } catch { /* koneksi usang */ }
        return;
      }
      this.koneksi = koneksi;
      this.berhentiMendengar = koneksi.saatTutup((kode, alasan) => {
        if (!this.aktif || generasi !== this.generasi) return;
        this.berhentiMendengar?.();
        this.berhentiMendengar = undefined;
        this.koneksi = undefined;
        if (kode === 4001 || kode === 1008) {
          this.aktif = false;
          this.ubahStatus('perlu-login');
          return;
        }
        this.jadwalkanUlang(generasi, alasan || `Koneksi ditutup dengan kode ${kode}`);
      });
      this.ubahStatus('tersambung');
    } catch {
      if (this.aktif && generasi === this.generasi) this.jadwalkanUlang(generasi, 'Handshake/tiket gagal');
    } finally {
      this.berjalan = false;
      // Jika mulai() dipanggil kembali ketika penerbitan tiket lama masih berjalan,
      // jalankan generasi terbaru setelah operasi lama benar-benar selesai.
      if (this.aktif && generasi !== this.generasi) void this.hubungkan(this.generasi);
    }
  }

  private jadwalkanUlang(generasi: number, _alasan: string): void {
    if (!this.aktif || generasi !== this.generasi) return;
    if (this.percobaan >= this.opsi.maksimumPercobaan) {
      this.aktif = false;
      this.ubahStatus('gagal');
      return;
    }
    const dasar = Math.min(this.opsi.jedaMaksimumMs, this.opsi.jedaAwalMs * (2 ** this.percobaan));
    const nilaiAcak = (this.opsi.acak || Math.random)();
    const acak = Number.isFinite(nilaiAcak) ? Math.min(1, Math.max(0, nilaiAcak)) : 0.5;
    const faktor = 1 - this.opsi.jitter + (2 * this.opsi.jitter * acak);
    const jeda = Math.max(1, Math.round(dasar * faktor));
    this.percobaan++;
    this.ubahStatus('menunggu');
    this.batalkanJadwal = this.jadwalkan(() => {
      this.batalkanJadwal = undefined;
      void this.hubungkan(generasi);
    }, jeda);
  }
}
