/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 456 — pemantauan kesehatan node realtime.
 */
export type StatusKesehatanNodeRealtime = 'memulai' | 'sehat' | 'terdegradasi' | 'tidak-sehat' | 'berhenti';
export type JadwalkanPemeriksaanNode = (tugas: () => void, jedaMs: number) => () => void;
export interface HasilPemeriksaanNodeRealtime { redis: boolean; presence: boolean; autentikasi: boolean; }
export interface CuplikanKesehatanNodeRealtime {
  status: StatusKesehatanNodeRealtime; diperiksaPada: number | null; berhasilPada: number | null;
  gagalBeruntun: number; alasan: string[];
}
export interface OpsiPemantauKesehatanNodeRealtime {
  periksa: () => Promise<HasilPemeriksaanNodeRealtime>; intervalMs: number; batasGagal: number;
  saatStatus?: (cuplikan: CuplikanKesehatanNodeRealtime) => void;
  sekarang?: () => number; jadwalkan?: JadwalkanPemeriksaanNode;
}
const jadwalkanTimer: JadwalkanPemeriksaanNode = (tugas, jeda) => {
  const timer = setTimeout(tugas, jeda); timer.unref?.(); return () => clearTimeout(timer);
};
/** Probe dependency diserialkan; status diagnostik tidak otomatis memutus socket/sesi. */
export class PemantauKesehatanNodeRealtime {
  private aktif = false; private sedangMemeriksa = false; private batalkan?: () => void;
  private status: StatusKesehatanNodeRealtime = 'memulai'; private diperiksaPada: number | null = null;
  private berhasilPada: number | null = null; private gagalBeruntun = 0; private alasan: string[] = [];
  private readonly sekarang: () => number; private readonly jadwalkan: JadwalkanPemeriksaanNode;
  constructor(private readonly opsi: OpsiPemantauKesehatanNodeRealtime) {
    if (typeof opsi?.periksa !== 'function') throw new TypeError('Pemeriksa dependency node wajib tersedia.');
    if (!Number.isSafeInteger(opsi.intervalMs) || opsi.intervalMs < 250 || opsi.intervalMs > 300_000)
      throw new RangeError('Interval pemeriksaan harus 250 ms sampai 5 menit.');
    if (!Number.isSafeInteger(opsi.batasGagal) || opsi.batasGagal < 1 || opsi.batasGagal > 100)
      throw new RangeError('Batas kegagalan harus 1 sampai 100.');
    this.sekarang = opsi.sekarang || Date.now; this.jadwalkan = opsi.jadwalkan || jadwalkanTimer;
  }
  public mulai(): () => void {
    if (this.aktif) return () => this.hentikan();
    this.aktif = true; void this.periksaSekarang(); return () => this.hentikan();
  }
  public hentikan(): void {
    if (!this.aktif && this.status === 'berhenti') return;
    this.aktif = false; this.batalkan?.(); this.batalkan = undefined; this.ubahStatus('berhenti', []);
  }
  public cuplikan(): CuplikanKesehatanNodeRealtime {
    return { status: this.status, diperiksaPada: this.diperiksaPada, berhasilPada: this.berhasilPada,
      gagalBeruntun: this.gagalBeruntun, alasan: [...this.alasan] };
  }
  public async periksaSekarang(): Promise<CuplikanKesehatanNodeRealtime> {
    if (!this.aktif || this.sedangMemeriksa) return this.cuplikan();
    this.sedangMemeriksa = true; const waktu = this.sekarang();
    let hasil: HasilPemeriksaanNodeRealtime | undefined;
    try { hasil = await this.opsi.periksa(); } catch { hasil = undefined; }
    this.sedangMemeriksa = false;
    if (!this.aktif) return this.cuplikan();
    this.diperiksaPada = waktu; const alasan: string[] = [];
    if (!hasil || hasil.redis !== true) alasan.push('redis');
    if (!hasil || hasil.presence !== true) alasan.push('presence');
    if (!hasil || hasil.autentikasi !== true) alasan.push('autentikasi');
    if (!alasan.length) {
      this.gagalBeruntun = 0; this.berhasilPada = waktu; this.ubahStatus('sehat', []);
    } else {
      this.gagalBeruntun++;
      this.ubahStatus(this.gagalBeruntun >= this.opsi.batasGagal ? 'tidak-sehat' : 'terdegradasi', alasan);
    }
    this.jadwalkanBerikutnya(); return this.cuplikan();
  }
  private jadwalkanBerikutnya(): void {
    if (!this.aktif) return; this.batalkan?.();
    this.batalkan = this.jadwalkan(() => { this.batalkan = undefined; void this.periksaSekarang(); }, this.opsi.intervalMs);
  }
  private ubahStatus(status: StatusKesehatanNodeRealtime, alasan: string[]): void {
    const berubah = this.status !== status || this.alasan.join('|') !== alasan.join('|');
    this.status = status; this.alasan = [...alasan];
    if (berubah) { try { this.opsi.saatStatus?.(this.cuplikan()); } catch { /* isolasi callback */ } }
  }
}
