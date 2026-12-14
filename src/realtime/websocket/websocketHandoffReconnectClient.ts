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
export interface KonteksSinkronisasiHandoffWebSocket {
  /** Ruang yang sebelumnya diikuti; identitas pengguna tidak pernah dikirim oleh klien. */
  ruang: string[];
  /** Nomor urut pesan terakhir yang telah diakui klien. */
  urutanTerakhirDiakui: number;
}
export interface OpsiKlienHandoffWebSocket {
  koneksiAwal: KoneksiWebSocketDapatDipantau;
  bukaKoneksi: (opsi: OpsiBukaHandoffWebSocket) => Promise<KoneksiWebSocketDapatDipantau>;
  sekarang?: () => number;
  saatKoneksiBerubah?: (koneksi: KoneksiWebSocketDapatDipantau, idNode: string) => void;
  /** Pasangkan kedua callback untuk mengaktifkan pemulihan ruang dan snapshot otoritatif. */
  ambilKonteks?: () => Promise<KonteksSinkronisasiHandoffWebSocket> | KonteksSinkronisasiHandoffWebSocket;
  /** Resolve true hanya setelah server mengakui pemulihan ruang dan sinkronisasi snapshot/replay. */
  pulihkanKonteks?: (koneksi: KoneksiWebSocketDapatDipantau, konteks: KonteksSinkronisasiHandoffWebSocket) => Promise<boolean>;
  batasWaktuSinkronisasiMs?: number;
}
export type HasilHandoffWebSocket =
  | { berhasil: true; idNode: string; alamat: string }
  | { berhasil: false; alasan: 'instruksi_tidak_valid' | 'kedaluwarsa' | 'sedang_berpindah' | 'gagal_menyambung' | 'gagal_sinkronisasi' | 'waktu_sinkronisasi_habis' };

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
        typeof opsi.bukaKoneksi !== 'function' ||
      (Boolean(opsi.ambilKonteks) !== Boolean(opsi.pulihkanKonteks))) {
      throw new TypeError('Koneksi awal dan pembuka koneksi handoff wajib tersedia.');
    }
    const batas = opsi.batasWaktuSinkronisasiMs ?? 8_000;
    if (!Number.isSafeInteger(batas) || batas < 100 || batas > 60_000) {
      throw new RangeError('Batas waktu sinkronisasi harus 100–60000 ms.');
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
      if (this.opsi.ambilKonteks && this.opsi.pulihkanKonteks) {
        const konteks = this.normalisasiKonteks(await this.opsi.ambilKonteks());
        if (!konteks) {
          try { koneksiBaru.tutup(); } catch { /* koneksi baru ditolak */ }
          return { berhasil: false, alasan: 'gagal_sinkronisasi' };
        }
        let timer: ReturnType<typeof setTimeout> | undefined;
        let habis = false;
        try {
          const sinkron = await Promise.race([
            this.opsi.pulihkanKonteks(koneksiBaru, konteks),
            new Promise<never>((_, tolak) => {
              timer = setTimeout(() => { habis = true; tolak(new Error('sinkronisasi_timeout')); }, this.opsi.batasWaktuSinkronisasiMs ?? 8_000);
            }),
          ]);
          if (sinkron !== true) {
            try { koneksiBaru.tutup(); } catch { /* koneksi baru ditolak */ }
            return { berhasil: false, alasan: 'gagal_sinkronisasi' };
          }
        } catch {
          try { koneksiBaru.tutup(); } catch { /* koneksi baru ditolak */ }
          return { berhasil: false, alasan: habis ? 'waktu_sinkronisasi_habis' : 'gagal_sinkronisasi' };
        } finally {
          if (timer) clearTimeout(timer);
        }
      }
      // Titik commit: autentikasi dan sinkronisasi aplikasi selesai; baru lepaskan socket lama.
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

  private normalisasiKonteks(nilai: unknown): KonteksSinkronisasiHandoffWebSocket | null {
    if (!nilai || typeof nilai !== 'object') return null;
    const x = nilai as Partial<KonteksSinkronisasiHandoffWebSocket>;
    if (!Array.isArray(x.ruang) || x.ruang.length > 100 ||
        !Number.isSafeInteger(x.urutanTerakhirDiakui) || (x.urutanTerakhirDiakui as number) < 0) return null;
    const ruang: string[] = [];
    const terlihat = new Set<string>();
    for (const mentah of x.ruang) {
      if (typeof mentah !== 'string') return null;
      const nama = mentah.trim().toLowerCase();
      if (!nama || nama.length > 100 || !/^[a-z0-9][a-z0-9._:-]*$/.test(nama)) return null;
      if (!terlihat.has(nama)) { terlihat.add(nama); ruang.push(nama); }
    }
    return { ruang, urutanTerakhirDiakui: x.urutanTerakhirDiakui as number };
  }
}
