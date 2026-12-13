/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 446 — pemantauan berkala validitas sesi WebSocket.
 */
import type { ProfilPenggunaWS } from '../types';

export type PemeriksaSesiWebSocket = (
  profil: ProfilPenggunaWS,
  tajuk: Record<string, string>
) => Promise<boolean> | boolean;

export type JadwalkanPemeriksaanSesi = (tugas: () => void, jedaMs: number) => () => void;

export interface OpsiPemantauSesiWebSocket {
  profil: ProfilPenggunaWS;
  tajuk: Record<string, string>;
  pemeriksa: PemeriksaSesiWebSocket;
  intervalMs: number;
  putus: () => void;
  jadwalkan?: JadwalkanPemeriksaanSesi;
}

const jadwalkanDenganTimer: JadwalkanPemeriksaanSesi = (tugas, jedaMs) => {
  const timer = setTimeout(tugas, jedaMs);
  timer.unref?.();
  return () => clearTimeout(timer);
};

/**
 * Pemeriksaan serial (tidak tumpang tindih), fail-closed, dan dapat dihentikan
 * saat soket ditutup. Pemeriksa harus membaca sumber sesi otoritatif.
 */
export class PemantauSesiWebSocket {
  private aktif = false;
  private batalkanJadwal?: () => void;
  private readonly opsi: OpsiPemantauSesiWebSocket;
  private readonly jadwalkan: JadwalkanPemeriksaanSesi;

  constructor(opsi: OpsiPemantauSesiWebSocket) {
    if (!opsi?.profil?.idPengguna || typeof opsi.pemeriksa !== 'function' ||
        typeof opsi.putus !== 'function') {
      throw new TypeError('Profil, pemeriksa sesi, dan tindakan pemutusan wajib tersedia.');
    }
    if (!Number.isFinite(opsi.intervalMs) || opsi.intervalMs < 0) {
      throw new RangeError('Interval verifikasi sesi harus berupa angka nol atau positif.');
    }
    this.opsi = opsi;
    this.jadwalkan = opsi.jadwalkan || jadwalkanDenganTimer;
  }

  public mulai(): () => void {
    if (this.aktif || this.opsi.intervalMs === 0) return () => this.hentikan();
    this.aktif = true;
    this.jadwalkanBerikutnya();
    return () => this.hentikan();
  }

  public hentikan(): void {
    this.aktif = false;
    this.batalkanJadwal?.();
    this.batalkanJadwal = undefined;
  }

  private jadwalkanBerikutnya(): void {
    if (!this.aktif) return;
    this.batalkanJadwal = this.jadwalkan(() => { void this.periksa(); }, this.opsi.intervalMs);
  }

  private async periksa(): Promise<void> {
    if (!this.aktif) return;
    this.batalkanJadwal = undefined;
    let valid = false;
    try {
      valid = (await this.opsi.pemeriksa(this.opsi.profil, this.opsi.tajuk)) === true;
    } catch {
      valid = false;
    }
    if (!this.aktif) return;
    if (!valid) {
      this.hentikan();
      this.opsi.putus();
      return;
    }
    this.jadwalkanBerikutnya();
  }
}
