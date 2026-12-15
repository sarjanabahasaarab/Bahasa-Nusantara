/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 455 — pemulihan subscription Redis dan rekonsiliasi node.
 */

export interface SumberKesiapanRedis {
  /** Dipanggil setiap kali koneksi Redis kembali siap setelah putus. */
  saatSiap(penangan: () => void | Promise<void>): () => void;
}
export interface KlienSubscriptionPemulihan<T> {
  subscribe(penangan: (pesan: T) => void | Promise<void>): Promise<unknown>;
  unsubscribe(): Promise<unknown>;
}
export interface OpsiPemulihanSubscription<T> {
  kesiapan: SumberKesiapanRedis;
  pelanggan: KlienSubscriptionPemulihan<T>;
  saatPesan: (pesan: T) => void | Promise<void>;
  saatGagal?: (kesalahan: unknown) => void;
}

/**
 * Mengelola satu subscription per proses. Kontrak kesiapan harus memancarkan
 * event hanya setelah koneksi baru siap; adapter Redis spesifik bertanggung
 * jawab menghubungkannya ke event "ready" klien yang dipakai.
 */
export function buatPemulihSubscriptionRedis<T>(opsi: OpsiPemulihanSubscription<T>) {
  if (!opsi?.kesiapan || typeof opsi.kesiapan.saatSiap !== 'function' ||
      !opsi?.pelanggan || typeof opsi.pelanggan.subscribe !== 'function' ||
      typeof opsi.pelanggan.unsubscribe !== 'function' ||
      typeof opsi.saatPesan !== 'function') {
    throw new TypeError('Kesiapan Redis, pelanggan, dan penangan pesan wajib tersedia.');
  }

  let berjalan = false;
  let melepasPendengar: (() => void) | undefined;
  let pemulihan: Promise<void> | undefined;
  let berhenti: Promise<void> | undefined;

  const laporkan = (kesalahan: unknown) => {
    try { opsi.saatGagal?.(kesalahan); } catch { /* callback diagnostik tidak boleh merusak lifecycle */ }
  };

  const pasangUlang = (): Promise<void> => {
    if (!berjalan) return Promise.resolve();
    if (pemulihan) return pemulihan;
    const tugas = (async () => {
      try {
        await opsi.pelanggan.subscribe(async pesan => {
          if (!berjalan) return;
          try { await opsi.saatPesan(pesan); } catch (kesalahan) { laporkan(kesalahan); }
        });
      } catch (kesalahan) {
        laporkan(kesalahan);
        throw kesalahan;
      }
    })();
    pemulihan = tugas;
    void tugas.finally(() => { if (pemulihan === tugas) pemulihan = undefined; }).catch(() => {});
    return tugas;
  };

  return {
    /** Aman dipanggil berulang; subscription awal hanya dibuat sekali. */
    mulai: async (): Promise<() => Promise<void>> => {
      if (berjalan) throw new Error('Pemulih subscription sudah berjalan.');
      berjalan = true;
      melepasPendengar = opsi.kesiapan.saatSiap(() => {
        if (berjalan) void pasangUlang().catch(() => {});
      });
      try {
        await pasangUlang();
      } catch (kesalahan) {
        berjalan = false;
        try { melepasPendengar?.(); } finally { melepasPendengar = undefined; }
        throw kesalahan;
      }
      let sudahDihentikan = false;
      return async () => {
        if (sudahDihentikan) return;
        sudahDihentikan = true;
        if (berhenti) return berhenti;
        berjalan = false;
        try { melepasPendengar?.(); } finally { melepasPendengar = undefined; }
        berhenti = (async () => {
          if (pemulihan) await pemulihan.catch(() => {});
          await opsi.pelanggan.unsubscribe();
        })();
        try { await berhenti; } finally { berhenti = undefined; }
      };
    },
    get aktif() { return berjalan; },
  };
}

import type {
  IdentitasNodeWebSocket,
  PenyimpanKehadiranWebSocket,
  KoneksiWebSocketTerdaftar,
} from './websocketClusterPresence';

/**
 * Menandai generasi proses baru sebelum membaca presence. Heartbeat dengan
 * idInstans baru menggantikan generasi lama untuk idNode yang sama; rekonsiliasi
 * kemudian membuang lease dari proses yang sudah mati.
 */
export async function rekonsiliasiAwalNodeWebSocket(opsi: {
  penyimpan: PenyimpanKehadiranWebSocket;
  identitas: IdentitasNodeWebSocket;
  sekarang: number;
  ttlNodeMs: number;
  sesiMasihAktif: (idSesi: string) => Promise<boolean>;
  putusKoneksiLokal: (koneksi: KoneksiWebSocketTerdaftar) => void | Promise<void>;
}) {
  if (!opsi?.penyimpan || typeof opsi.penyimpan.perbaruiNode !== 'function' ||
      typeof opsi.penyimpan.rekonsiliasi !== 'function' ||
      typeof opsi.sesiMasihAktif !== 'function' ||
      typeof opsi.putusKoneksiLokal !== 'function') {
    throw new TypeError('Penyimpan kehadiran dan pemeriksa sesi wajib tersedia.');
  }
  await opsi.penyimpan.perbaruiNode(opsi.identitas, opsi.sekarang, opsi.ttlNodeMs);
  const hasil = await opsi.penyimpan.rekonsiliasi(opsi.sekarang);
  const milikNodeIni = hasil.koneksiAktif.filter(k =>
    k.idNode === opsi.identitas.idNode && k.idInstans === opsi.identitas.idInstans
  );
  let sesiDitolak = 0;
  for (const koneksi of milikNodeIni) {
    let aktif = false;
    try { aktif = (await opsi.sesiMasihAktif(koneksi.idSesi)) === true; } catch { aktif = false; }
    if (!aktif) {
      await opsi.putusKoneksiLokal(koneksi);
      sesiDitolak++;
    }
  }
  return { ...hasil, koneksiDiperiksa: milikNodeIni.length, sesiDitolak };
}
