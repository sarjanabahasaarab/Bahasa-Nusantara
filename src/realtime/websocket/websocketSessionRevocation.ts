/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 443 — kontrak saluran pencabutan sesi lintas instance.
 */

/** Adapter Redis Pub/Sub atau bus pesan bersama dapat memenuhi kontrak ini. */
export interface SaluranPencabutanSesiWebSocket {
  terbitkan(idSesi: string): Promise<void>;
  berlangganan(penangan: (idSesi: string) => void | Promise<void>): (() => void) | Promise<() => void>;
}

/** Validasi fail-closed untuk profil hasil autentikasi tiket. */
export async function verifikasiSesiWebSocket(
  profil: { idPengguna?: string; metadata?: Record<string, unknown> } | null | undefined,
  pemeriksa: ((profil: any, tajuk: Record<string, string>) => Promise<boolean> | boolean) | undefined,
  tajuk: Record<string, string>
): Promise<boolean> {
  if (!profil?.idPengguna) return false;
  if (!pemeriksa) return true;
  const idSesi = profil.metadata?.idSesi;
  if (typeof idSesi !== 'string' || !idSesi.trim()) return false;
  try {
    return (await pemeriksa(profil, tajuk)) === true;
  } catch {
    return false;
  }
}


/**
 * Fase 444 — adapter Redis Pub/Sub untuk node-redis v4/v5.
 *
 * Gunakan dua client berbeda: publisher dan subscriber. Client subscriber
 * harus mengelola reconnect dan memulihkan subscription sesuai kebijakan
 * library Redis yang digunakan.
 */
export interface KlienRedisPenerbitWebSocket {
  publish(saluran: string, pesan: string): Promise<number>;
}
export interface KlienRedisPelangganWebSocket {
  subscribe(saluran: string, penangan: (pesan: string, saluran: string) => void): Promise<unknown>;
  unsubscribe(saluran: string): Promise<unknown>;
}
export interface OpsiSaluranPencabutanRedis {
  penerbit: KlienRedisPenerbitWebSocket;
  pelanggan: KlienRedisPelangganWebSocket;
  awalanSaluran?: string;
}

interface PesanPencabutanSesi {
  versi: 1;
  jenis: 'cabut-sesi';
  idSesi: string;
}

const validasiIdSesiRedis = (idSesi: unknown): idSesi is string =>
  typeof idSesi === 'string' && idSesi.trim().length > 0 &&
  idSesi.length <= 256 && !/[\\u0000-\\u001f\\u007f]/.test(idSesi);

/** Implementasi nyata Redis Pub/Sub tanpa mengunci proyek pada satu paket klien. */
export class SaluranPencabutanSesiRedis implements SaluranPencabutanSesiWebSocket {
  private readonly penerbit: KlienRedisPenerbitWebSocket;
  private readonly pelanggan: KlienRedisPelangganWebSocket;
  private readonly namaSaluran: string;

  constructor(opsi: OpsiSaluranPencabutanRedis) {
    if (!opsi?.penerbit || typeof opsi.penerbit.publish !== 'function' ||
        !opsi?.pelanggan || typeof opsi.pelanggan.subscribe !== 'function' ||
        typeof opsi.pelanggan.unsubscribe !== 'function') {
      throw new TypeError('Klien Redis penerbit dan pelanggan wajib mendukung Pub/Sub.');
    }
    const awalan = opsi.awalanSaluran ?? 'nusantara:ws:revocation:v1';
    if (!/^[a-zA-Z0-9:_-]{1,120}$/.test(awalan)) throw new TypeError('Awalan saluran Redis tidak valid.');
    this.penerbit = opsi.penerbit;
    this.pelanggan = opsi.pelanggan;
    this.namaSaluran = awalan;
  }

  public async terbitkan(idSesi: string): Promise<void> {
    if (!validasiIdSesiRedis(idSesi)) throw new TypeError('ID sesi pencabutan tidak valid.');
    const pesan: PesanPencabutanSesi = { versi: 1, jenis: 'cabut-sesi', idSesi };
    // Error Redis sengaja diteruskan agar logout tidak dianggap berhasil.
    await this.penerbit.publish(this.namaSaluran, JSON.stringify(pesan));
  }

  public async berlangganan(
    penangan: (idSesi: string) => void | Promise<void>
  ): Promise<() => void> {
    if (typeof penangan !== 'function') throw new TypeError('Penangan pencabutan wajib berupa fungsi.');
    let aktif = true;
    await this.pelanggan.subscribe(this.namaSaluran, (isi, saluran) => {
      if (!aktif || saluran !== this.namaSaluran || typeof isi !== 'string') return;
      let pesan: unknown;
      try { pesan = JSON.parse(isi); } catch { return; }
      if (!pesan || typeof pesan !== 'object') return;
      const data = pesan as Partial<PesanPencabutanSesi>;
      if (data.versi !== 1 || data.jenis !== 'cabut-sesi' || !validasiIdSesiRedis(data.idSesi)) return;
      try {
        const hasil = penangan(data.idSesi);
        if (hasil && typeof (hasil as Promise<void>).then === 'function') {
          void (hasil as Promise<void>).catch(() => { /* isolasi error handler agar subscriber tetap hidup */ });
        }
      } catch { /* pesan individual tidak boleh merusak loop subscriber */ }
    });
    return () => {
      if (!aktif) return;
      aktif = false;
      void this.pelanggan.unsubscribe(this.namaSaluran).catch(() => {
        // Client Redis dapat sedang terputus; subscription dibersihkan oleh client saat reconnect/close.
      });
    };
  }
}


/**
 * Fase 454 — penghubung pencabutan sesi perangkat ke seluruh node WebSocket.
 * Setiap node membuat adaptor sendiri dengan publisher/subscriber Redis bersama.
 * Callback pemutusan lokal hanya menutup socket pada proses yang menerima pesan.
 */
export interface OpsiJembatanPencabutanPerangkatLintasNode {
  saluran: SaluranPencabutanSesiWebSocket;
  cabutSesiPusat: (idSesi: string) => Promise<void>;
  putusSesiLokal: (idSesi: string) => void | Promise<void>;
}

export function buatJembatanPencabutanPerangkatLintasNode(opsi: OpsiJembatanPencabutanPerangkatLintasNode) {
  if (!opsi?.saluran || typeof opsi.saluran.terbitkan !== 'function' ||
      typeof opsi.saluran.berlangganan !== 'function' ||
      typeof opsi.cabutSesiPusat !== 'function' || typeof opsi.putusSesiLokal !== 'function') {
    throw new TypeError('Saluran, pencabut sesi pusat, dan pemutus socket lokal wajib tersedia.');
  }
  return {
    /** Cabut sumber autentikasi lebih dahulu; jika gagal, jangan terbitkan pesan. */
    cabutSesi: async (idSesi: string): Promise<void> => {
      if (!validasiIdSesiRedis(idSesi)) throw new TypeError('ID sesi perangkat tidak valid.');
      await opsi.cabutSesiPusat(idSesi);
      await opsi.saluran.terbitkan(idSesi);
    },
    /** Dipanggil sekali saat bootstrap node; kembalikan fungsi untuk shutdown bersih. */
    mulai: async (): Promise<() => void> => await opsi.saluran.berlangganan(async idSesi => {
      if (!validasiIdSesiRedis(idSesi)) return;
      await opsi.putusSesiLokal(idSesi);
    }),
  };
}
