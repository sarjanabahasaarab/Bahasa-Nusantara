/**
 * Fase 357 — siklus hidup kunci enkripsi arsip audit NAS.
 *
 * Semua operasi berjalan di executable host tepercaya. Adapter native wajib
 * menyimpan kunci secara create-only dan memperbarui penunjuk aktif secara atomik.
 * Modul ini sengaja tidak menyediakan operasi penghapusan kunci historis.
 */
import { randomBytes, randomUUID } from 'node:crypto';
import type { KunciArsipAuditNAS } from './audit-paket-nas-crypto';

const ID_VALID = /^[a-zA-Z0-9._-]{1,80}$/;

export interface PenyimpananSiklusKunciNAS {
  /** Harus gagal jika ID sudah ada; tidak boleh menimpa kunci lama. */
  simpanKunciBaru(id: string, kunci: Uint8Array): Promise<void>;
  /** Harus mengganti penunjuk aktif secara atomik setelah memvalidasi ID. */
  tetapkanKunciAktif(id: string): Promise<void>;
  ambilKunciAktif(): Promise<KunciArsipAuditNAS>;
  ambilKunci(id: string): Promise<KunciArsipAuditNAS | null>;
}

function validasiKunci(hasil: KunciArsipAuditNAS | null, id?: string): void {
  if (!hasil || typeof hasil.id !== 'string' || !ID_VALID.test(hasil.id) ||
      (id !== undefined && hasil.id !== id) ||
      !(hasil.kunci instanceof Uint8Array) || hasil.kunci.byteLength !== 32) {
    throw new Error('Kunci AES-256 dari penyimpanan OS tidak valid.');
  }
}

/**
 * Membuat dan mengaktifkan kunci baru. Kunci disimpan lebih dahulu, diverifikasi
 * lewat pembacaan ulang, baru penunjuk aktif diganti. Jika aktivasi gagal,
 * kunci lama tidak disentuh dan kunci baru yang tersimpan tetap aman sebagai
 * kunci tidak aktif; tidak ada penghapusan otomatis.
 */
export function buatPengelolaSiklusKunciNAS(
  penyimpanan: PenyimpananSiklusKunciNAS,
  buatId: () => string = () => 'nas-' + randomUUID(),
  buatMaterial: () => Uint8Array = () => new Uint8Array(randomBytes(32)),
) {
  if (!penyimpanan ||
      typeof penyimpanan.simpanKunciBaru !== 'function' ||
      typeof penyimpanan.tetapkanKunciAktif !== 'function' ||
      typeof penyimpanan.ambilKunciAktif !== 'function' ||
      typeof penyimpanan.ambilKunci !== 'function') {
    throw new Error('Adapter siklus kunci OS belum lengkap.');
  }

  async function aktifkanKunciTersimpan(id: string): Promise<{ berhasil: true; id: string }> {
    if (typeof id !== 'string' || !ID_VALID.test(id)) throw new Error('ID kunci tidak valid.');
    const hasil = await penyimpanan.ambilKunci(id);
    try {
      validasiKunci(hasil, id);
      await penyimpanan.tetapkanKunciAktif(id);
      return { berhasil: true, id };
    } finally {
      hasil?.kunci?.fill(0);
    }
  }

  return {
    async buatDanAktifkan(): Promise<{ berhasil: true; id: string }> {
      const id = buatId();
      if (typeof id !== 'string' || !ID_VALID.test(id)) throw new Error('Pembuat ID menghasilkan ID yang tidak valid.');
      const material = buatMaterial();
      if (!(material instanceof Uint8Array) || material.byteLength !== 32) {
        material?.fill?.(0);
        throw new Error('Pembuat material harus menghasilkan tepat 32 byte acak.');
      }
      try {
        // Adapter wajib menerapkan create-only; benturan ID tidak boleh menimpa.
        await penyimpanan.simpanKunciBaru(id, material);
        const verifikasi = await penyimpanan.ambilKunci(id);
        try { validasiKunci(verifikasi, id); }
        finally { verifikasi?.kunci?.fill(0); }
        await penyimpanan.tetapkanKunciAktif(id);
        return { berhasil: true, id };
      } finally {
        material.fill(0);
      }
    },
    aktifkanKunciTersimpan,
    async periksaKunciArsip(id: string): Promise<{ tersedia: boolean; id: string }> {
      if (typeof id !== 'string' || !ID_VALID.test(id)) throw new Error('ID kunci arsip tidak valid.');
      const hasil = await penyimpanan.ambilKunci(id);
      try {
        validasiKunci(hasil, id);
        return { tersedia: true, id };
      } finally { hasil?.kunci?.fill(0); }
    },
    async status(): Promise<{ idAktif: string }> {
      const hasil = await penyimpanan.ambilKunciAktif();
      try {
        validasiKunci(hasil);
        return { idAktif: hasil.id };
      } finally { hasil.kunci.fill(0); }
    },
  };
}
