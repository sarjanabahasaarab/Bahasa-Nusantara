/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 485 — adaptor kontrak outbox untuk host native Android/Desktop.
 */
import type {
  PesanTertundaWebSocket,
  PenyimpananPesanTertundaWebSocket,
} from './websocketClientOutbox';

export type PlatformOutboxNative = 'android' | 'desktop';

export interface JembatanOutboxNative {
  panggil<T>(metode: string, argumen: Record<string, unknown>): Promise<T>;
}

function validasiPesan(pesan: PesanTertundaWebSocket): void {
  if (!pesan || typeof pesan !== 'object' ||
      typeof pesan.identitasPengguna !== 'string' || !pesan.identitasPengguna.trim() ||
      typeof pesan.idPesan !== 'string' || !pesan.idPesan.trim() ||
      typeof pesan.acara !== 'string' || !pesan.acara.trim() ||
      typeof pesan.ruang !== 'string' || !pesan.ruang.trim() ||
      !Number.isFinite(pesan.dibuatPada) ||
      !Number.isSafeInteger(pesan.percobaan) || pesan.percobaan < 0) {
    throw new TypeError('Record outbox native tidak valid.');
  }
  const payload = JSON.stringify(pesan.data);
  if (payload === undefined || new TextEncoder().encode(payload).byteLength > 1024 * 1024) {
    throw new TypeError('Payload outbox native tidak valid atau melebihi 1 MiB.');
  }
}

function validasiIdentitas(identitas: string): void {
  if (typeof identitas !== 'string' || !identitas.trim() ||
      identitas !== identitas.trim() || /[\x00-\x1f\x7f]/.test(identitas)) {
    throw new TypeError('Identitas pengguna outbox tidak valid.');
  }
}

/**
 * Bridge host wajib menerapkan operasi SQLite secara transaksional,
 * memisahkan kunci (identitasPengguna, idPesan), dan mengembalikan data
 * hanya untuk akun yang diminta. Tidak ada akses native implisit/global.
 */
export class PenyimpananOutboxNativeBridge implements PenyimpananPesanTertundaWebSocket {
  constructor(
    public readonly platform: PlatformOutboxNative,
    private readonly jembatan: JembatanOutboxNative,
  ) {
    if (platform !== 'android' && platform !== 'desktop') {
      throw new TypeError('Platform outbox native tidak didukung.');
    }
    if (!jembatan || typeof jembatan.panggil !== 'function') {
      throw new TypeError('Jembatan outbox native wajib disediakan.');
    }
  }

  public async simpan(pesan: PesanTertundaWebSocket): Promise<void> {
    validasiPesan(pesan);
    const hasil = await this.jembatan.panggil<{ berhasil: boolean }>(
      'outbox.simpan', { platform: this.platform, pesan: { ...pesan } },
    );
    if (!hasil || hasil.berhasil !== true) throw new Error('Host native gagal menyimpan outbox.');
  }

  public async daftar(identitasPengguna: string): Promise<PesanTertundaWebSocket[]> {
    validasiIdentitas(identitasPengguna);
    const hasil = await this.jembatan.panggil<PesanTertundaWebSocket[]>(
      'outbox.daftar', { platform: this.platform, identitasPengguna },
    );
    if (!Array.isArray(hasil)) throw new Error('Host native mengembalikan daftar outbox yang tidak valid.');
    return hasil.filter(p => p && p.identitasPengguna === identitasPengguna)
      .map(p => ({ ...p }));
  }

  public async hapus(identitasPengguna: string, idPesan: string): Promise<boolean> {
    validasiIdentitas(identitasPengguna);
    if (typeof idPesan !== 'string' || !idPesan.trim() ||
        idPesan !== idPesan.trim() || /[\x00-\x1f\x7f]/.test(idPesan)) return false;
    const hasil = await this.jembatan.panggil<{ dihapus: boolean }>(
      'outbox.hapus', { platform: this.platform, identitasPengguna, idPesan },
    );
    return hasil?.dihapus === true;
  }
}
