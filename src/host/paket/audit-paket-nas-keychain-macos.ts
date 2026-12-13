/**
 * Fase 354 — adapter host macOS Keychain untuk kunci arsip audit NAS.
 * Binding native wajib menggunakan Security.framework:
 * SecItemCopyMatching, SecItemAdd/SecItemUpdate, dan pelepasan CF objects.
 */
import { buatPenyediaKunciArsipAuditOS, type PenyimpananRahasiaOS } from './audit-paket-nas-key-provider';
import type { KunciArsipAuditNAS } from './audit-paket-nas-crypto';

export interface ItemKeychainGenericPassword {
  kelas: 'generic-password';
  data: Uint8Array;
}

/** Bridge native menangani CFData/CFDictionary dan CFRelease di sisi native. */
export interface MacOSKeychainNative {
  baca(service: string, account: string): Promise<ItemKeychainGenericPassword | null>;
  tulis(
    service: string,
    account: string,
    data: Uint8Array,
    akses: 'when-unlocked-this-device-only' | 'after-first-unlock-this-device-only',
  ): Promise<void>;
}

export interface OpsiKeychainMacOS {
  native: MacOSKeychainNative;
  platform?: string;
  akses?: 'when-unlocked-this-device-only' | 'after-first-unlock-this-device-only';
}

const SERVICE = 'com.nusantara.os.nas-audit';
const ACCOUNT_AKTIF = 'active';
const ID_VALID = /^[a-zA-Z0-9._-]{1,80}$/;
const BATAS_DATA = 2560;

function salinData(data: Uint8Array): Uint8Array {
  if (!(data instanceof Uint8Array) || data.byteLength < 1 || data.byteLength > BATAS_DATA) {
    throw new Error('Data item macOS Keychain memiliki ukuran yang tidak valid.');
  }
  return new Uint8Array(data);
}

function validasiNative(native: MacOSKeychainNative): void {
  if (!native || typeof native.baca !== 'function' || typeof native.tulis !== 'function') {
    throw new Error('Binding native macOS Keychain belum dikonfigurasi.');
  }
}

export function buatPenyimpananRahasiaMacOSKeychain(opsi: OpsiKeychainMacOS): PenyimpananRahasiaOS {
  if ((opsi.platform ?? process.platform) !== 'darwin') {
    throw new Error('macOS Keychain hanya tersedia pada macOS.');
  }
  validasiNative(opsi.native);

  async function baca(account: string): Promise<Uint8Array | null> {
    const item = await opsi.native.baca(SERVICE, account);
    if (item === null) return null;
    if (!item || item.kelas !== 'generic-password') {
      throw new Error('Kelas item macOS Keychain tidak sesuai.');
    }
    try {
      return salinData(item.data);
    } finally {
      item.data.fill(0);
    }
  }

  async function ambilKunci(id: string): Promise<KunciArsipAuditNAS | null> {
    if (typeof id !== 'string' || !ID_VALID.test(id)) {
      throw new Error('ID kunci arsip tidak valid.');
    }
    const data = await baca('key/' + id);
    if (!data) return null;
    if (data.byteLength !== 32) {
      data.fill(0);
      throw new Error('Data kunci Keychain harus tepat 32 byte AES-256.');
    }
    const kunci = new Uint8Array(data);
    data.fill(0);
    return { id, kunci };
  }

  return {
    async ambilKunciAktif(): Promise<KunciArsipAuditNAS> {
      const data = await baca(ACCOUNT_AKTIF);
      if (!data) throw new Error('Penunjuk kunci aktif tidak ditemukan di macOS Keychain.');
      let id: string;
      try {
        id = new TextDecoder('utf-8', { fatal: true }).decode(data);
      } finally {
        data.fill(0);
      }
      if (!ID_VALID.test(id)) throw new Error('Penunjuk kunci aktif macOS tidak valid.');
      const kunci = await ambilKunci(id);
      if (!kunci) throw new Error('Kunci aktif tidak ditemukan di macOS Keychain.');
      return kunci;
    },
    ambilKunci,
  };
}

/** Provisioning hanya boleh dipanggil oleh executable host/admin tepercaya. */
export async function simpanKunciArsipAuditMacOS(
  opsi: OpsiKeychainMacOS,
  id: string,
  kunci: Uint8Array,
  aktif = false,
): Promise<void> {
  if ((opsi.platform ?? process.platform) !== 'darwin') {
    throw new Error('macOS Keychain hanya tersedia pada macOS.');
  }
  validasiNative(opsi.native);
  if (typeof id !== 'string' || !ID_VALID.test(id) ||
      !(kunci instanceof Uint8Array) || kunci.byteLength !== 32) {
    throw new Error('ID atau material kunci AES-256 tidak valid.');
  }
  const keyCopy = new Uint8Array(kunci);
  const akses = opsi.akses ?? 'when-unlocked-this-device-only';
  try {
    await opsi.native.tulis(SERVICE, 'key/' + id, keyCopy, akses);
    if (aktif) {
      const pointer = new TextEncoder().encode(id);
      try {
        await opsi.native.tulis(SERVICE, ACCOUNT_AKTIF, pointer, akses);
      } finally {
        pointer.fill(0);
      }
    }
  } finally {
    keyCopy.fill(0);
  }
}

/** Provider siap-injeksi ke DependensiHostPaketNAS. */
export function buatProviderKunciArsipAuditMacOS(opsi: OpsiKeychainMacOS) {
  return buatPenyediaKunciArsipAuditOS(buatPenyimpananRahasiaMacOSKeychain(opsi));
}
