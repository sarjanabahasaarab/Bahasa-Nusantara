/**
 * Fase 358 — penghubung lifecycle kunci NAS ke native secret stores.
 *
 * Binding dijalankan oleh executable host dan harus memakai API OS asli:
 * Linux Secret Service, Windows Credential Manager, atau macOS Keychain.
 * Tidak ada fallback file/plaintext. Operasi create-only dan perubahan pointer
 * aktif atomik adalah prasyarat kontrak native.
 */
import type { KunciArsipAuditNAS } from './audit-paket-nas-crypto';
import type { PenyimpananSiklusKunciNAS } from './audit-paket-nas-key-lifecycle';

export type PlatformKeyLifecycleNAS = 'linux' | 'win32' | 'darwin';

export interface NativeKeyLifecycleNAS {
  /** Simpan sebagai item rahasia baru; wajib menolak ID yang sudah ada. */
  simpanKunciBaru(id: string, material: Uint8Array): Promise<void>;
  /** Ubah pointer aktif secara atomik; wajib memastikan target sudah ada. */
  tetapkanKunciAktifAtomik(id: string): Promise<void>;
  bacaKunciAktif(): Promise<KunciArsipAuditNAS>;
  bacaKunci(id: string): Promise<KunciArsipAuditNAS | null>;
}

export interface OpsiNativeKeyLifecycleNAS {
  platform: PlatformKeyLifecycleNAS;
  native: NativeKeyLifecycleNAS;
}

const ID_VALID = /^[a-zA-Z0-9._-]{1,80}$/;

function validasiNative(native: NativeKeyLifecycleNAS): void {
  if (!native || typeof native.simpanKunciBaru !== 'function' ||
      typeof native.tetapkanKunciAktifAtomik !== 'function' ||
      typeof native.bacaKunciAktif !== 'function' ||
      typeof native.bacaKunci !== 'function') {
    throw new Error('Binding native lifecycle keychain belum lengkap.');
  }
}

function validasiHasil(hasil: KunciArsipAuditNAS | null, id?: string): void {
  if (!hasil || typeof hasil.id !== 'string' || !ID_VALID.test(hasil.id) ||
      (id !== undefined && hasil.id !== id) ||
      !(hasil.kunci instanceof Uint8Array) || hasil.kunci.byteLength !== 32) {
    throw new Error('Native keychain mengembalikan kunci atau identitas yang tidak valid.');
  }
}

export function buatPenyimpananSiklusKunciNASNative(
  opsi: OpsiNativeKeyLifecycleNAS,
): PenyimpananSiklusKunciNAS {
  if (!opsi || !['linux', 'win32', 'darwin'].includes(opsi.platform)) {
    throw new Error('Platform native lifecycle tidak didukung.');
  }
  validasiNative(opsi.native);

  return {
    async simpanKunciBaru(id, material) {
      if (!ID_VALID.test(id) || !(material instanceof Uint8Array) || material.byteLength !== 32) {
        throw new Error('ID atau material kunci AES-256 tidak valid.');
      }
      const salinan = new Uint8Array(material);
      try {
        await opsi.native.simpanKunciBaru(id, salinan);
      } finally {
        salinan.fill(0);
      }
    },
    async tetapkanKunciAktif(id) {
      if (!ID_VALID.test(id)) throw new Error('ID kunci aktif tidak valid.');
      const hasil = await opsi.native.bacaKunci(id);
      try {
        validasiHasil(hasil, id);
        await opsi.native.tetapkanKunciAktifAtomik(id);
      } finally {
        hasil?.kunci?.fill(0);
      }
    },
    async ambilKunciAktif() {
      const hasil = await opsi.native.bacaKunciAktif();
      try {
        validasiHasil(hasil);
        return { id: hasil.id, kunci: new Uint8Array(hasil.kunci) };
      } finally {
        hasil?.kunci?.fill(0);
      }
    },
    async ambilKunci(id) {
      if (!ID_VALID.test(id)) throw new Error('ID kunci arsip tidak valid.');
      const hasil = await opsi.native.bacaKunci(id);
      if (hasil === null) return null;
      try {
        validasiHasil(hasil, id);
        return { id: hasil.id, kunci: new Uint8Array(hasil.kunci) };
      } finally {
        hasil.kunci.fill(0);
      }
    },
  };
}

/** Pemeriksaan platform mencegah executable memakai binding OS yang keliru. */
export function buatPenyimpananSiklusKunciLinux(native: NativeKeyLifecycleNAS, platform = process.platform) {
  if (platform !== 'linux') throw new Error('Lifecycle Secret Service hanya dapat dipakai pada Linux.');
  return buatPenyimpananSiklusKunciNASNative({ platform: 'linux', native });
}
export function buatPenyimpananSiklusKunciWindows(native: NativeKeyLifecycleNAS, platform = process.platform) {
  if (platform !== 'win32') throw new Error('Lifecycle Credential Manager hanya dapat dipakai pada Windows.');
  return buatPenyimpananSiklusKunciNASNative({ platform: 'win32', native });
}
export function buatPenyimpananSiklusKunciMacOS(native: NativeKeyLifecycleNAS, platform = process.platform) {
  if (platform !== 'darwin') throw new Error('Lifecycle Keychain hanya dapat dipakai pada macOS.');
  return buatPenyimpananSiklusKunciNASNative({ platform: 'darwin', native });
}
