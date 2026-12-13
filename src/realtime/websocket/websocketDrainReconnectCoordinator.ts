/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 460 — koordinasi drain dan reconnect bertiket lintas node.
 */
import type { KoneksiKlienWS } from '../types';
import type { OpsiPenerbitanTiketWebSocket } from './websocketTicketStore';
import type { TujuanKoneksiRealtime } from './websocketNodeRouting';

export interface PenerbitTiketReconnectWebSocket {
  terbitkan(opsi: OpsiPenerbitanTiketWebSocket): Promise<{ tiket: string; kedaluwarsaPada: number }>;
}
export interface PengendaliGatewayDrainWebSocket {
  aturDrainOperator(drain: boolean): Promise<void>;
  pilihTujuanKoneksiBaru(): Promise<TujuanKoneksiRealtime>;
}
export interface OpsiKoordinatorDrainWebSocket {
  gateway: PengendaliGatewayDrainWebSocket;
  tiket: PenerbitTiketReconnectWebSocket;
  daftarKoneksi: () => Iterable<Pick<KoneksiKlienWS, 'profil' | 'kirim'>>;
  jumlahKoneksi: () => number;
  cakupanTiket?: string;
  masaBerlakuTiketMs?: number;
  sekarang?: () => number;
  tidur?: (jedaMs: number) => Promise<void>;
}
export interface HasilMulaiDrainWebSocket {
  tujuan: TujuanKoneksiRealtime;
  diperintahkanReconnect: number;
  dilewati: number;
  gagal: number;
}
export interface HasilTungguDrainWebSocket {
  selesai: boolean;
  koneksiTersisa: number;
  waktuTungguMs: number;
}
const tidurBawaan = (ms: number) => new Promise<void>(resolve => setTimeout(resolve, ms));
const teksWajib = (nilai: unknown, nama: string): asserts nilai is string => {
  if (typeof nilai !== 'string' || !nilai.trim() || nilai.length > 256) {
    throw new TypeError(`${nama} wajib berupa teks 1–256 karakter.`);
  }
};

/**
 * Menghentikan admission lebih dahulu, lalu mengirim instruksi reconnect
 * beserta tiket sekali pakai untuk setiap koneksi yang memiliki sesi terverifikasi.
 * Socket aktif tidak dipindahkan atau diputus paksa oleh koordinator ini.
 */
export class KoordinatorDrainReconnectWebSocket {
  private readonly sekarang: () => number;
  private readonly tidur: (jedaMs: number) => Promise<void>;
  private readonly cakupan: string;
  private readonly masaBerlakuTiketMs: number;

  constructor(private readonly opsi: OpsiKoordinatorDrainWebSocket) {
    if (!opsi?.gateway || typeof opsi.gateway.aturDrainOperator !== 'function' ||
        typeof opsi.gateway.pilihTujuanKoneksiBaru !== 'function' ||
        !opsi.tiket || typeof opsi.tiket.terbitkan !== 'function' ||
        typeof opsi.daftarKoneksi !== 'function' || typeof opsi.jumlahKoneksi !== 'function') {
      throw new TypeError('Gateway, penerbit tiket, dan sumber koneksi wajib tersedia.');
    }
    this.sekarang = opsi.sekarang || Date.now;
    this.tidur = opsi.tidur || tidurBawaan;
    this.cakupan = opsi.cakupanTiket ?? 'ws:connect';
    this.masaBerlakuTiketMs = opsi.masaBerlakuTiketMs ?? 30_000;
    teksWajib(this.cakupan, 'Cakupan tiket');
    if (!Number.isSafeInteger(this.masaBerlakuTiketMs) ||
        this.masaBerlakuTiketMs < 1 || this.masaBerlakuTiketMs > 120_000) {
      throw new RangeError('Masa berlaku tiket reconnect harus 1–120.000 ms.');
    }
  }

  /** Aman dipanggil saat operasi pemeliharaan; admission ditutup sebelum target dipilih. */
  public async mulaiDrain(alasan = 'pemeliharaan'): Promise<HasilMulaiDrainWebSocket> {
    teksWajib(alasan, 'Alasan drain');
    await this.opsi.gateway.aturDrainOperator(true);
    // Jika tidak ada node sehat lain, node tetap tertutup untuk koneksi baru.
    const tujuan = await this.opsi.gateway.pilihTujuanKoneksiBaru();
    let diperintahkanReconnect = 0;
    let dilewati = 0;
    let gagal = 0;
    for (const koneksi of this.opsi.daftarKoneksi()) {
      const profil = koneksi?.profil;
      const idPengguna = profil?.idPengguna;
      const idSesi = profil?.metadata?.idSesi;
      if (typeof idPengguna !== 'string' || !idPengguna.trim() ||
          typeof idSesi !== 'string' || !idSesi.trim()) {
        dilewati++;
        continue;
      }
      try {
        const terbitan = await this.opsi.tiket.terbitkan({
          idPengguna,
          idSesi,
          cakupan: this.cakupan,
          masaBerlakuMs: this.masaBerlakuTiketMs,
        });
        if (!terbitan || typeof terbitan.tiket !== 'string' ||
            !/^[a-f0-9]{64}$/i.test(terbitan.tiket) ||
            !Number.isSafeInteger(terbitan.kedaluwarsaPada) ||
            terbitan.kedaluwarsaPada <= this.sekarang()) {
          throw new Error('Penerbit mengembalikan tiket reconnect yang tidak valid.');
        }
        koneksi.kirim(JSON.stringify({
          tipe: 'sistem',
          acara: 'reconnect_diperlukan',
          versi: 1,
          alasan,
          tujuan: { idNode: tujuan.idNode, alamat: tujuan.alamat },
          protokolTiket: 'nusantara-auth',
          tiket: terbitan.tiket,
          kedaluwarsaPada: terbitan.kedaluwarsaPada,
        }));
        diperintahkanReconnect++;
      } catch {
        gagal++;
      }
    }
    return { tujuan, diperintahkanReconnect, dilewati, gagal };
  }

  /**
   * Menunggu klien menutup koneksi lama secara sukarela setelah tersambung ke
   * node tujuan. Timeout hanya melaporkan sisa koneksi; tidak memutus socket.
   */
  public async tungguKoneksiKosong(opsi: {
    batasWaktuMs: number;
    intervalPeriksaMs?: number;
  }): Promise<HasilTungguDrainWebSocket> {
    const batasWaktuMs = opsi?.batasWaktuMs;
    const intervalPeriksaMs = opsi?.intervalPeriksaMs ?? 250;
    if (!Number.isSafeInteger(batasWaktuMs) || batasWaktuMs < 0 ||
        !Number.isSafeInteger(intervalPeriksaMs) || intervalPeriksaMs < 1 || intervalPeriksaMs > 10_000) {
      throw new RangeError('Batas waktu atau interval pemeriksaan drain tidak valid.');
    }
    const mulai = this.sekarang();
    while (true) {
      const tersisa = this.opsi.jumlahKoneksi();
      if (!Number.isSafeInteger(tersisa) || tersisa < 0) {
        throw new TypeError('Jumlah koneksi aktif tidak valid.');
      }
      const waktuTungguMs = Math.max(0, this.sekarang() - mulai);
      if (tersisa === 0) return { selesai: true, koneksiTersisa: 0, waktuTungguMs };
      if (waktuTungguMs >= batasWaktuMs) {
        return { selesai: false, koneksiTersisa: tersisa, waktuTungguMs };
      }
      await this.tidur(Math.min(intervalPeriksaMs, batasWaktuMs - waktuTungguMs));
    }
  }

  /** Pembukaan kembali harus menjadi tindakan operator yang eksplisit. */
  public async bukaPenerimaan(): Promise<void> {
    await this.opsi.gateway.aturDrainOperator(false);
  }
}
