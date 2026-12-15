/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 492 — fencing sesi native untuk menutup celah pergantian akun.
 */
import type { PesanTertundaWebSocket, PenyimpananPesanTertundaWebSocket } from './websocketClientOutbox';
import type { DataOutboxNativeSesi, KonteksSesiOutboxNative } from './websocketClientOutboxNativeSession';

export type PengikatSesiOutboxNative = Pick<KonteksSesiOutboxNative, 'idSesi' | 'generasi'>;

/**
 * Host wajib membandingkan pengikat dengan sesi autentikasi aktif DI DALAM
 * operasi SQLite yang sama. Pengikat bukan bukti autentikasi; principal tetap
 * berasal dari host. Pengikat lama harus ditolak, bukan dialihkan ke akun baru.
 */
export interface JembatanOutboxNativeDenganFencing {
  konteksSesiAktif(): Promise<KonteksSesiOutboxNative | null>;
  simpanDalamSesi(pengikat: PengikatSesiOutboxNative, pesan: DataOutboxNativeSesi): Promise<{ berhasil: boolean }>;
  daftarDalamSesi(pengikat: PengikatSesiOutboxNative): Promise<DataOutboxNativeSesi[]>;
  hapusDalamSesi(pengikat: PengikatSesiOutboxNative, idPesan: string): Promise<{ dihapus: boolean }>;
}

function pengikatDari(k: KonteksSesiOutboxNative | null): PengikatSesiOutboxNative {
  if (!k || !k.identitasPengguna.trim() || !k.idSesi.trim() ||
      !Number.isSafeInteger(k.generasi) || k.generasi < 0) {
    throw new Error('Sesi autentikasi native tidak tersedia atau tidak valid.');
  }
  return Object.freeze({ idSesi: k.idSesi, generasi: k.generasi });
}

function sama(a: PengikatSesiOutboxNative, b: PengikatSesiOutboxNative): boolean {
  return a.idSesi === b.idSesi && a.generasi === b.generasi;
}

export class PenyimpananOutboxNativeDenganFencing implements PenyimpananPesanTertundaWebSocket {
  constructor(private readonly host: JembatanOutboxNativeDenganFencing) {
    if (!host || typeof host.konteksSesiAktif !== 'function' ||
        typeof host.simpanDalamSesi !== 'function' || typeof host.daftarDalamSesi !== 'function' ||
        typeof host.hapusDalamSesi !== 'function') {
      throw new TypeError('Host wajib menyediakan API outbox native dengan fencing lengkap.');
    }
  }

  private async ambil(identitas: string): Promise<PengikatSesiOutboxNative> {
    const konteks = await this.host.konteksSesiAktif();
    const pengikat = pengikatDari(konteks);
    if (konteks!.identitasPengguna !== identitas) {
      throw new Error('Identitas tidak cocok dengan sesi host aktif.');
    }
    return pengikat;
  }

  private async pastikanMasihAktif(pengikat: PengikatSesiOutboxNative): Promise<void> {
    const sekarang = pengikatDari(await this.host.konteksSesiAktif());
    if (!sama(pengikat, sekarang)) throw new Error('Operasi outbox dibatalkan: generasi sesi telah berubah.');
  }

  async simpan(pesan: PesanTertundaWebSocket): Promise<void> {
    const pengikat = await this.ambil(pesan.identitasPengguna);
    const { identitasPengguna: _identitas, ...data } = pesan;
    await this.pastikanMasihAktif(pengikat);
    const hasil = await this.host.simpanDalamSesi(pengikat, data);
    if (hasil?.berhasil !== true) throw new Error('Host menolak operasi outbox karena sesi usang atau penyimpanan gagal.');
  }

  async daftar(identitasPengguna: string): Promise<PesanTertundaWebSocket[]> {
    const pengikat = await this.ambil(identitasPengguna);
    await this.pastikanMasihAktif(pengikat);
    const hasil = await this.host.daftarDalamSesi(pengikat);
    if (!Array.isArray(hasil)) throw new Error('Host mengembalikan daftar outbox tidak valid.');
    return hasil.map(p => ({ ...p, identitasPengguna }));
  }

  async hapus(identitasPengguna: string, idPesan: string): Promise<boolean> {
    if (typeof idPesan !== 'string' || !idPesan.trim() || idPesan !== idPesan.trim()) return false;
    const pengikat = await this.ambil(identitasPengguna);
    await this.pastikanMasihAktif(pengikat);
    const hasil = await this.host.hapusDalamSesi(pengikat, idPesan);
    return hasil?.dihapus === true;
  }
}
