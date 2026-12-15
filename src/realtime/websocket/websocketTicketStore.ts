/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Fase 440 — tiket WebSocket sekali pakai dan pencabutan sesi.
 *
 * Penyimpanan ini sengaja bersifat in-memory dan hanya aman untuk satu proses.
 * Produksi multi-instance wajib mengganti penyimpanan dengan operasi consume
 * atomik dan pencabutan sesi bersama (mis. Redis/Lua atau transaksi database).
 */
import { acakHex, sha256Hex } from '../../autentikasi/kriptoAman';

export interface KlaimTiketWebSocket {
  idPengguna: string;
  idSesi: string;
  cakupan: string;
  kedaluwarsaPada: number;
}

export interface OpsiPenerbitanTiketWebSocket {
  idPengguna: string;
  idSesi: string;
  cakupan: string;
  masaBerlakuMs?: number;
}

interface CatatanTiket {
  hashTiket: string;
  klaim: KlaimTiketWebSocket;
}

export interface OpsiPenyimpananTiketWebSocket {
  masaBerlakuDefaultMs?: number;
  masaBerlakuMaksimumMs?: number;
  kapasitasMaksimum?: number;
  sekarang?: () => number;
  buatRahasia?: () => string;
}

const validasiIdentitas = (nilai: string, nama: string): void => {
  if (typeof nilai !== 'string' || nilai.trim().length === 0 || nilai.length > 256) {
    throw new TypeError(`${nama} wajib berupa teks 1–256 karakter.`);
  }
};

/**
 * Penerbit tiket opaque 256-bit, berumur pendek, sekali pakai.
 * Tidak menyimpan rahasia mentah; hanya SHA-256 tiket yang disimpan.
 */
export class PenyimpananTiketWebSocketSekaliPakai {
  private readonly tiket = new Map<string, CatatanTiket>();
  private readonly sesiDicabutSampai = new Map<string, number>();
  private readonly sekarang: () => number;
  private readonly buatRahasia: () => string;
  private readonly masaBerlakuDefaultMs: number;
  private readonly masaBerlakuMaksimumMs: number;
  private readonly kapasitasMaksimum: number;

  constructor(opsi: OpsiPenyimpananTiketWebSocket = {}) {
    this.sekarang = opsi.sekarang || Date.now;
    this.buatRahasia = opsi.buatRahasia || (() => acakHex(32));
    this.masaBerlakuDefaultMs = opsi.masaBerlakuDefaultMs ?? 30_000;
    this.masaBerlakuMaksimumMs = opsi.masaBerlakuMaksimumMs ?? 120_000;
    this.kapasitasMaksimum = opsi.kapasitasMaksimum ?? 10_000;
    if (!Number.isSafeInteger(this.masaBerlakuDefaultMs) || this.masaBerlakuDefaultMs < 1 ||
        !Number.isSafeInteger(this.masaBerlakuMaksimumMs) ||
        this.masaBerlakuMaksimumMs < this.masaBerlakuDefaultMs ||
        !Number.isSafeInteger(this.kapasitasMaksimum) || this.kapasitasMaksimum < 1) {
      throw new RangeError('Konfigurasi masa berlaku atau kapasitas tiket tidak valid.');
    }
  }

  /** Terbitkan tiket hanya setelah backend memastikan sesi pengguna masih aktif. */
  public terbitkan(opsi: OpsiPenerbitanTiketWebSocket): { tiket: string; kedaluwarsaPada: number } {
    validasiIdentitas(opsi.idPengguna, 'idPengguna');
    validasiIdentitas(opsi.idSesi, 'idSesi');
    validasiIdentitas(opsi.cakupan, 'cakupan');
    const sekarang = this.sekarang();
    this.bersihkanKedaluwarsa(sekarang);
    const dicabutSampai = this.sesiDicabutSampai.get(opsi.idSesi) || 0;
    if (dicabutSampai > sekarang) throw new Error('Sesi telah dicabut.');
    if (this.tiket.size >= this.kapasitasMaksimum) throw new Error('Kapasitas tiket WebSocket penuh.');

    const ttl = opsi.masaBerlakuMs ?? this.masaBerlakuDefaultMs;
    if (!Number.isSafeInteger(ttl) || ttl < 1 || ttl > this.masaBerlakuMaksimumMs) {
      throw new RangeError('Masa berlaku tiket di luar batas kebijakan.');
    }

    const rahasia = this.buatRahasia();
    if (typeof rahasia !== 'string' || !/^[a-f0-9]{64}$/i.test(rahasia)) {
      throw new Error('Generator tiket harus menghasilkan 256-bit hex yang aman.');
    }
    const hashTiket = sha256Hex(rahasia);
    if (this.tiket.has(hashTiket)) throw new Error('Terjadi benturan tiket; terbitkan ulang.');
    const kedaluwarsaPada = sekarang + ttl;
    this.tiket.set(hashTiket, {
      hashTiket,
      klaim: { idPengguna: opsi.idPengguna, idSesi: opsi.idSesi, cakupan: opsi.cakupan, kedaluwarsaPada },
    });
    return { tiket: rahasia, kedaluwarsaPada };
  }

  /**
   * Mengonsumsi tiket secara sinkron sebelum mengembalikan klaim.
   * Dalam satu event loop, penghapusan ini mencegah dua handshake memakai tiket sama.
   */
  public validasiDanKonsumsi(
    rahasia: string,
    konteks: { cakupan: string; idSesi?: string }
  ): KlaimTiketWebSocket | null {
    if (typeof rahasia !== 'string' || !/^[a-f0-9]{64}$/i.test(rahasia) ||
        typeof konteks?.cakupan !== 'string') return null;
    const hashTiket = sha256Hex(rahasia);
    const catatan = this.tiket.get(hashTiket);
    if (!catatan) return null;

    // Konsumsi dilakukan sebelum memeriksa klaim agar tiket tak bisa dicoba ulang
    // dengan konteks berbeda setelah tebakan pertama.
    this.tiket.delete(hashTiket);
    const sekarang = this.sekarang();
    if (catatan.klaim.kedaluwarsaPada <= sekarang) return null;
    if (catatan.klaim.cakupan !== konteks.cakupan) return null;
    if (konteks.idSesi !== undefined && catatan.klaim.idSesi !== konteks.idSesi) return null;
    if ((this.sesiDicabutSampai.get(catatan.klaim.idSesi) || 0) > sekarang) return null;
    return { ...catatan.klaim };
  }

  /** Adapter langsung untuk KonfigurasiWebSocket.autentikator. */
  public buatAutentikator(cakupan = 'ws:connect'): (
    token: string,
    tajuk: Record<string, string>
  ) => { idPengguna: string; peran: string; metadata: { idSesi: string } } | null {
    return (token: string) => {
      const klaim = this.validasiDanKonsumsi(token, { cakupan });
      if (!klaim) return null;
      return {
        idPengguna: klaim.idPengguna,
        peran: 'pengguna',
        metadata: { idSesi: klaim.idSesi },
      };
    };
  }

  /** Cabut semua tiket sesi dan blokir penerbitan ulang sampai batas TTL maksimum berlalu. */
  public cabutSesi(idSesi: string): number {
    validasiIdentitas(idSesi, 'idSesi');
    const sekarang = this.sekarang();
    this.bersihkanKedaluwarsa(sekarang);
    if (!this.sesiDicabutSampai.has(idSesi) && this.sesiDicabutSampai.size >= this.kapasitasMaksimum) {
      throw new Error('Kapasitas daftar pencabutan penuh; pencabutan tidak dapat dicatat.');
    }
    this.sesiDicabutSampai.set(idSesi, sekarang + this.masaBerlakuMaksimumMs);
    let dicabut = 0;
    for (const [hash, catatan] of this.tiket) {
      if (catatan.klaim.idSesi === idSesi) {
        this.tiket.delete(hash);
        dicabut++;
      }
    }
    return dicabut;
  }

  public bersihkanKedaluwarsa(sekarang = this.sekarang()): number {
    let dibersihkan = 0;
    for (const [hash, catatan] of this.tiket) {
      if (catatan.klaim.kedaluwarsaPada <= sekarang) {
        this.tiket.delete(hash);
        dibersihkan++;
      }
    }
    for (const [idSesi, sampai] of this.sesiDicabutSampai) {
      if (sampai <= sekarang) this.sesiDicabutSampai.delete(idSesi);
    }
    return dibersihkan;
  }

  public statistik(): { tiketAktif: number; sesiDicabut: number } {
    this.bersihkanKedaluwarsa();
    return { tiketAktif: this.tiket.size, sesiDicabut: this.sesiDicabutSampai.size };
  }
}
