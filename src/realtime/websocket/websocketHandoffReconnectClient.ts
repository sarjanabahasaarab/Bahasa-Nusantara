/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 461 — klien handoff reconnect yang mempertahankan socket lama sampai socket baru terbuka.
 */
import type { KoneksiWebSocketDapatDipantau } from './websocketReconnectManager';

export interface InstruksiHandoffWebSocket {
  tipe: 'sistem';
  acara: 'reconnect_diperlukan';
  versi: 1;
  alasan: string;
  tujuan: { idNode: string; alamat: string };
  protokolTiket: 'nusantara-auth';
  tiket: string;
  kedaluwarsaPada: number;
}
export interface OpsiBukaHandoffWebSocket {
  alamat: string;
  subprotokol: string;
  idNodeTujuan: string;
}
export interface OpsiKlienHandoffWebSocket {
  koneksiAwal: KoneksiWebSocketDapatDipantau;
  bukaKoneksi: (opsi: OpsiBukaHandoffWebSocket) => Promise<KoneksiWebSocketDapatDipantau>;
  sekarang?: () => number;
  saatKoneksiBerubah?: (koneksi: KoneksiWebSocketDapatDipantau, idNode: string) => void;
}
export type HasilHandoffWebSocket =
  | { berhasil: true; idNode: string; alamat: string }
  | { berhasil: false; alasan: 'instruksi_tidak_valid' | 'kedaluwarsa' | 'sedang_berpindah' | 'gagal_menyambung' };

const validasiInstruksi = (nilai: unknown): nilai is InstruksiHandoffWebSocket => {
  if (!nilai || typeof nilai !== 'object') return false;
  const x = nilai as Partial<InstruksiHandoffWebSocket>;
  if (x.tipe !== 'sistem' || x.acara !== 'reconnect_diperlukan' || x.versi !== 1 ||
      x.protokolTiket !== 'nusantara-auth' || typeof x.tiket !== 'string' ||
      !/^[a-f0-9]{64}$/i.test(x.tiket) || !Number.isSafeInteger(x.kedaluwarsaPada) ||
      typeof x.alasan !== 'string' || x.alasan.length > 256 ||
      !x.tujuan || typeof x.tujuan.idNode !== 'string' ||
      !/^[a-zA-Z0-9._-]{1,128}$/.test(x.tujuan.idNode) ||
      typeof x.tujuan.alamat !== 'string' || x.tujuan.alamat.length > 2048) return false;
  try {
    const url = new URL(x.tujuan.alamat);
    if (url.protocol !== 'wss:' || !url.hostname || url.username || url.password ||
        url.search || url.hash) return false;
  } catch { return false; }
  return true;
};

/**
 * Menerima event reconnect dari socket terautentikasi. Tiket tidak pernah
 * diminta ulang atau dipakai ulang: setiap instruksi hanya memicu satu handshake.
 */
export class PengelolaHandoffReconnectWebSocket {
  private koneksi: KoneksiWebSocketDapatDipantau;
  private idNode?: string;
  private berpindah = false;
  private readonly sekarang: () => number;

  constructor(private readonly opsi: OpsiKlienHandoffWebSocket) {
    if (!opsi?.koneksiAwal || typeof opsi.koneksiAwal.saatTutup !== 'function' ||
        typeof opsi.koneksiAwal.tutup !== 'function' ||
        typeof opsi.bukaKoneksi !== 'function') {
      throw new TypeError('Koneksi awal dan pembuka koneksi handoff wajib tersedia.');
    }
    this.koneksi = opsi.koneksiAwal;
    this.sekarang = opsi.sekarang || Date.now;
  }

  public dapatkanKoneksiAktif(): KoneksiWebSocketDapatDipantau { return this.koneksi; }
  public dapatkanNodeAktif(): string | undefined { return this.idNode; }
  public sedangBerpindah(): boolean { return this.berpindah; }

  public async tanganiInstruksi(nilai: unknown): Promise<HasilHandoffWebSocket> {
    if (!validasiInstruksi(nilai)) return { berhasil: false, alasan: 'instruksi_tidak_valid' };
    if (nilai.kedaluwarsaPada <= this.sekarang()) return { berhasil: false, alasan: 'kedaluwarsa' };
    if (this.berpindah) return { berhasil: false, alasan: 'sedang_berpindah' };
    this.berpindah = true;
    const koneksiLama = this.koneksi;
    try {
      const koneksiBaru = await this.opsi.bukaKoneksi({
        alamat: nilai.tujuan.alamat,
        idNodeTujuan: nilai.tujuan.idNode,
        subprotokol: `nusantara-auth.${nilai.tiket}`,
      });
      if (!koneksiBaru || typeof koneksiBaru.saatTutup !== 'function' ||
          typeof koneksiBaru.tutup !== 'function') {
        throw new Error('Transport handoff tidak menghasilkan koneksi yang dapat dipantau.');
      }
      // Titik commit: koneksi baru telah terbuka; baru sekarang lepaskan koneksi lama.
      this.koneksi = koneksiBaru;
      this.idNode = nilai.tujuan.idNode;
      try { koneksiLama.tutup(); } catch { /* koneksi lama mungkin sudah ditutup */ }
      try { this.opsi.saatKoneksiBerubah?.(koneksiBaru, nilai.tujuan.idNode); } catch { /* callback UI terisolasi */ }
      return { berhasil: true, idNode: nilai.tujuan.idNode, alamat: nilai.tujuan.alamat };
    } catch {
      // Koneksi lama tetap aktif; tiket sekali pakai dianggap telah dicoba dan tidak digunakan ulang.
      return { berhasil: false, alasan: 'gagal_menyambung' };
    } finally {
      this.berpindah = false;
    }
  }
}
