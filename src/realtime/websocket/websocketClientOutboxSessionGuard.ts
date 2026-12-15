/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 486 — pembatas outbox berdasarkan identitas sesi yang sedang aktif.
 */
import type {
  PesanTertundaWebSocket,
  PenyimpananPesanTertundaWebSocket,
} from './websocketClientOutbox';

export type PenyediaIdentitasSesiOutbox = () => string | null | undefined | Promise<string | null | undefined>;

/**
 * Membatasi operasi outbox ke akun yang dikembalikan host autentikasi.
 * Ini lapisan perlindungan sisi klien; host native tetap wajib memverifikasi
 * sesi secara mandiri dan tidak boleh mempercayai identitas dari renderer.
 */
export class PenyimpananOutboxTerikatSesi implements PenyimpananPesanTertundaWebSocket {
  constructor(
    private readonly penyimpanan: PenyimpananPesanTertundaWebSocket,
    private readonly identitasSesiAktif: PenyediaIdentitasSesiOutbox,
  ) {
    if (!penyimpanan || typeof penyimpanan.simpan !== 'function' ||
        typeof penyimpanan.daftar !== 'function' || typeof penyimpanan.hapus !== 'function') {
      throw new TypeError('Penyimpanan outbox wajib menyediakan operasi lengkap.');
    }
    if (typeof identitasSesiAktif !== 'function') {
      throw new TypeError('Penyedia identitas sesi aktif wajib disediakan.');
    }
  }

  public async simpan(pesan: PesanTertundaWebSocket): Promise<void> {
    if (!pesan || typeof pesan !== 'object') throw new TypeError('Pesan outbox tidak valid.');
    await this.pastikanSesi(pesan.identitasPengguna);
    await this.penyimpanan.simpan({ ...pesan });
  }

  public async daftar(identitasPengguna: string): Promise<PesanTertundaWebSocket[]> {
    await this.pastikanSesi(identitasPengguna);
    const hasil = await this.penyimpanan.daftar(identitasPengguna);
    if (!Array.isArray(hasil)) throw new Error('Penyimpanan outbox mengembalikan daftar tidak valid.');
    return hasil.filter(p => p && p.identitasPengguna === identitasPengguna).map(p => ({ ...p }));
  }

  public async hapus(identitasPengguna: string, idPesan: string): Promise<boolean> {
    await this.pastikanSesi(identitasPengguna);
    if (typeof idPesan !== 'string' || !idPesan.trim() || idPesan !== idPesan.trim()) return false;
    return this.penyimpanan.hapus(identitasPengguna, idPesan);
  }

  private async pastikanSesi(identitasDiminta: string): Promise<void> {
    if (typeof identitasDiminta !== 'string' || !identitasDiminta.trim() ||
        identitasDiminta !== identitasDiminta.trim()) {
      throw new TypeError('Identitas pengguna outbox tidak valid.');
    }
    const aktif = await this.identitasSesiAktif();
    if (typeof aktif !== 'string' || !aktif.trim() || aktif !== aktif.trim()) {
      throw new Error('Sesi autentikasi tidak tersedia; operasi outbox ditolak.');
    }
    if (aktif !== identitasDiminta) {
      throw new Error('Identitas outbox tidak sesuai dengan sesi aktif.');
    }
  }
}
