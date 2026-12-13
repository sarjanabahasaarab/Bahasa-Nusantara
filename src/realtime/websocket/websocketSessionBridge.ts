/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 442 — jembatan siklus hidup sesi autentikasi dan tiket WebSocket.
 */
import type { LayananAutentikasi } from '../../autentikasi/layanan';
import type { ResponsWeb } from '../../web/jenis';

export interface PenyimpananTiketWebSocketSesi {
  terbitkan(opsi: { idPengguna: string; idSesi: string; cakupan: string; masaBerlakuMs?: number }):
    { tiket: string; kedaluwarsaPada: number } | Promise<{ tiket: string; kedaluwarsaPada: number }>;
  cabutSesi(idSesi: string): number | Promise<number>;
}

export interface OpsiPenghubungSesiWebSocket {
  layananAutentikasi: LayananAutentikasi;
  penyimpananTiket: PenyimpananTiketWebSocketSesi;
  cakupan?: string;
  putusKoneksiSesi?: (idSesi: string) => number | Promise<number>;
  siarkanPencabutanSesi?: (idSesi: string) => void | Promise<void>;
}

/** Identitas selalu diturunkan dari token sesi terverifikasi, bukan masukan klien. */
export class PenghubungSesiTiketWebSocket {
  private readonly layanan: LayananAutentikasi;
  private readonly penyimpanan: PenyimpananTiketWebSocketSesi;
  private readonly cakupan: string;
  private readonly putusKoneksiSesi?: (idSesi: string) => number | Promise<number>;
  private readonly siarkanPencabutanSesi?: (idSesi: string) => void | Promise<void>;

  constructor(opsi: OpsiPenghubungSesiWebSocket) {
    if (!opsi?.layananAutentikasi || !opsi?.penyimpananTiket) {
      throw new TypeError('Layanan autentikasi dan penyimpanan tiket wajib disediakan.');
    }
    this.layanan = opsi.layananAutentikasi;
    this.penyimpanan = opsi.penyimpananTiket;
    this.cakupan = opsi.cakupan || 'ws:connect';
    this.putusKoneksiSesi = opsi.putusKoneksiSesi;
    this.siarkanPencabutanSesi = opsi.siarkanPencabutanSesi;
  }

  public async terbitkan(tokenSesi: string, masaBerlakuMs?: number): Promise<{ tiket: string; kedaluwarsaPada: number }> {
    const sesi = this.layanan.validasiSesi(tokenSesi);
    if (!sesi) throw new Error('Sesi autentikasi tidak valid atau telah kedaluwarsa.');
    const pengguna = this.layanan.repoPengguna.cariBerdasarkanId(sesi.pengguna_id);
    if (!pengguna || pengguna.status !== 'aktif') {
      this.layanan.pengelolaSesi.hapusSesi(tokenSesi);
      throw new Error('Akun tidak aktif; tiket WebSocket tidak diterbitkan.');
    }
    return this.penyimpanan.terbitkan({
      idPengguna: String(pengguna.id), idSesi: sesi.id, cakupan: this.cakupan,
      ...(masaBerlakuMs === undefined ? {} : { masaBerlakuMs }),
    });
  }

  /** Pencabutan harus berhasil sebelum logout dinyatakan selesai. */
  public async logout(tokenSesi: string, respons?: ResponsWeb): Promise<boolean> {
    const sesi = this.layanan.validasiSesi(tokenSesi);
    if (!sesi) return this.layanan.logout(tokenSesi, respons);
    await this.penyimpanan.cabutSesi(sesi.id);
    await this.siarkanPencabutanSesi?.(sesi.id);
    await this.putusKoneksiSesi?.(sesi.id);
    return this.layanan.logout(tokenSesi, respons);
  }

  public async rotasiSesi(tokenLama: string, ipKlien?: string, userAgent?: string):
    Promise<{ sesi: import('../../autentikasi/jenis').Sesi; tokenMentah: string; token: string } | null> {
    const sesiLama = this.layanan.validasiSesi(tokenLama);
    if (!sesiLama) return null;
    await this.penyimpanan.cabutSesi(sesiLama.id);
    await this.putusKoneksiSesi?.(sesiLama.id);
    return this.layanan.rotasiSesi(tokenLama, ipKlien, userAgent);
  }
}
