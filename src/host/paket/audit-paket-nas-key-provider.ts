/**
 * Fase 351 — kontrak penyedia kunci arsip audit berbasis secret-store OS.
 *
 * Modul ini adalah adapter batas host, bukan keychain palsu: executable wajib
 * menginjeksi operasi native (Keychain/Secret Service/credential vault).
 * Tidak ada fallback berkas, environment variable, localStorage, atau kunci bawaan.
 */
import type { KunciArsipAuditNAS } from './audit-paket-nas-crypto';

export interface PenyimpananRahasiaOS {
  /** Mengambil kunci aktif untuk enkripsi arsip baru. */
  ambilKunciAktif(): Promise<KunciArsipAuditNAS>;
  /** Mengambil kunci lama berdasarkan ID envelope untuk dekripsi. */
  ambilKunci(id: string): Promise<KunciArsipAuditNAS | null>;
}

const ID_VALID = /^[a-zA-Z0-9._-]{1,80}$/;

function salinKunciValid(kunci: KunciArsipAuditNAS, idDiminta?: string): KunciArsipAuditNAS {
  if (!kunci || typeof kunci.id !== 'string' || !ID_VALID.test(kunci.id) ||
      (idDiminta !== undefined && kunci.id !== idDiminta) ||
      !(kunci.kunci instanceof Uint8Array) || kunci.kunci.byteLength !== 32) {
    throw new Error('Secret-store OS mengembalikan identitas atau material AES-256 yang tidak valid.');
  }
  return { id: kunci.id, kunci: new Uint8Array(kunci.kunci) };
}

/**
 * Mengubah API native keychain menjadi provider yang dipakai host NAS.
 * Kesalahan native dan kunci tidak ditemukan tetap gagal tertutup.
 */
export function buatPenyediaKunciArsipAuditOS(penyimpanan: PenyimpananRahasiaOS) {
  if (!penyimpanan || typeof penyimpanan.ambilKunciAktif !== 'function' ||
      typeof penyimpanan.ambilKunci !== 'function') {
    throw new Error('Adapter keychain OS harus menyediakan operasi kunci aktif dan lookup ID.');
  }
  return async (idKunci?: string): Promise<KunciArsipAuditNAS> => {
    if (idKunci !== undefined) {
      if (typeof idKunci !== 'string' || !ID_VALID.test(idKunci)) {
        throw new Error('ID kunci arsip tidak valid.');
      }
      const lama = await penyimpanan.ambilKunci(idKunci);
      if (!lama) throw new Error('Kunci arsip lama tidak ditemukan di keychain OS.');
      return salinKunciValid(lama, idKunci);
    }
    return salinKunciValid(await penyimpanan.ambilKunciAktif());
  };
}
