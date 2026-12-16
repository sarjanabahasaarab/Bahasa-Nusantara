/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Fase 466 — adaptor Redis Pub/Sub untuk pesan ruang lintas node.
 *
 * Pub/Sub hanya menjadi jalur notifikasi live. Riwayat dan pemulihan gap
 * tetap bersumber dari jurnal replay Redis yang persisten.
 */
import { sha256Hex } from '../../autentikasi/kriptoAman';
import type { PesanReplayRealtime } from './websocketMessageReplayRedis';
import type { LanggananSinkronisasiRealtime } from './websocketSnapshotSyncCoordinator';

export interface PenerbitRedisRuangRealtime {
  publish(saluran: string, pesan: string): Promise<number>;
}
export interface PelangganRedisRuangRealtime {
  subscribe(saluran: string, penangan: (pesan: string, saluran: string) => void): Promise<unknown>;
  unsubscribe(saluran: string): Promise<unknown>;
}
export interface OpsiBusRuangRedisRealtime {
  penerbit: PenerbitRedisRuangRealtime;
  pelanggan: PelangganRedisRuangRealtime;
  /** Membaca sequence tertinggi dari jurnal durable setelah subscribe aktif. */
  ambilUrutanTerbaru(ruang: string): Promise<number>;
  awalanSaluran?: string;
  saatGalatPesan?: (galat: unknown) => void;
}

const validasiRuang = (ruang: unknown): ruang is string =>
  typeof ruang === 'string' && ruang.trim().length > 0 &&
  ruang.length <= 128 && !/[\x00-\x1f\x7f]/.test(ruang);
const validasiPesan = (v: unknown): v is PesanReplayRealtime =>
  !!v && typeof v === 'object' &&
  typeof (v as PesanReplayRealtime).id === 'string' &&
  (v as PesanReplayRealtime).id.length > 0 && (v as PesanReplayRealtime).id.length <= 128 &&
  validasiRuang((v as PesanReplayRealtime).ruang) &&
  Number.isSafeInteger((v as PesanReplayRealtime).urutan) &&
  (v as PesanReplayRealtime).urutan > 0 &&
  Number.isSafeInteger((v as PesanReplayRealtime).dibuatPada) &&
  (v as PesanReplayRealtime).dibuatPada >= 0 &&
  Object.prototype.hasOwnProperty.call(v, 'muatan');

/**
 * Adapter node-redis v4/v5 generik. Sediakan client subscriber terpisah dari
 * publisher. Panggil langgani sebelum membaca watermark agar event selama
 * proses sinkronisasi dapat ditahan oleh koordinator.
 */
export class BusRuangRealtimeRedis {
  private readonly awalan: string;
  constructor(private readonly opsi: OpsiBusRuangRedisRealtime) {
    if (!opsi?.penerbit || typeof opsi.penerbit.publish !== 'function' ||
        !opsi?.pelanggan || typeof opsi.pelanggan.subscribe !== 'function' ||
        typeof opsi.pelanggan.unsubscribe !== 'function' ||
        typeof opsi.ambilUrutanTerbaru !== 'function') {
      throw new TypeError('Publisher, subscriber, dan pembaca watermark Redis wajib tersedia.');
    }
    this.awalan = opsi.awalanSaluran ?? 'nusantara:realtime:ruang:v1';
    if (!/^[a-zA-Z0-9:_-]{1,100}$/.test(this.awalan)) {
      throw new TypeError('Awalan saluran Redis tidak valid.');
    }
  }

  private saluran(ruang: string): string {
    if (!validasiRuang(ruang)) throw new TypeError('Nama ruang tidak valid.');
    return `${this.awalan}:${sha256Hex(ruang)}`;
  }

  /** Terbitkan notifikasi pesan yang sudah lebih dahulu disimpan ke jurnal. */
  async terbitkan<T>(pesan: PesanReplayRealtime<T>): Promise<number> {
    if (!validasiPesan(pesan)) throw new TypeError('Envelope pesan realtime tidak valid.');
    let isi: string;
    try { isi = JSON.stringify({ versi: 1, jenis: 'pesan-ruang', pesan }); }
    catch { throw new TypeError('Pesan realtime tidak dapat diserialisasi.'); }
    if (new TextEncoder().encode(isi).byteLength > 65_536) {
      throw new RangeError('Notifikasi realtime melampaui batas 64 KiB.');
    }
    // Kegagalan publish diteruskan; pemanggil harus menjadwalkan replay ulang.
    return this.opsi.penerbit.publish(this.saluran(pesan.ruang), isi);
  }

  /** Subscription diaktifkan dahulu, baru watermark jurnal dibaca. */
  async langgani<T = unknown>(input: {
    ruang: string;
    terima: (pesan: PesanReplayRealtime<T>) => void;
  }): Promise<LanggananSinkronisasiRealtime<T>> {
    if (!input || typeof input.terima !== 'function') {
      throw new TypeError('Callback penerima pesan wajib berupa fungsi.');
    }
    const ruang = input.ruang.trim();
    const saluran = this.saluran(ruang);
    let aktif = true;
    await this.opsi.pelanggan.subscribe(saluran, (isi, namaSaluran) => {
      if (!aktif || namaSaluran !== saluran || typeof isi !== 'string' ||
          new TextEncoder().encode(isi).byteLength > 65_536) return;
      try {
        const envelope = JSON.parse(isi) as { versi?: number; jenis?: string; pesan?: unknown };
        if (envelope?.versi !== 1 || envelope.jenis !== 'pesan-ruang' ||
            !validasiPesan(envelope.pesan) || envelope.pesan.ruang !== ruang) return;
        input.terima(envelope.pesan as PesanReplayRealtime<T>);
      } catch (galat) {
        try { this.opsi.saatGalatPesan?.(galat); } catch { /* isolasi diagnostik */ }
      }
    });
    try {
      const urutanBatas = await this.opsi.ambilUrutanTerbaru(ruang);
      if (!Number.isSafeInteger(urutanBatas) || urutanBatas < 0) {
        throw new Error('Watermark jurnal Redis tidak valid.');
      }
      return {
        urutanBatas,
        tutup: async () => {
          if (!aktif) return;
          aktif = false;
          await this.opsi.pelanggan.unsubscribe(saluran);
        },
      };
    } catch (galat) {
      aktif = false;
      await this.opsi.pelanggan.unsubscribe(saluran).catch(() => {});
      throw galat;
    }
  }
}
