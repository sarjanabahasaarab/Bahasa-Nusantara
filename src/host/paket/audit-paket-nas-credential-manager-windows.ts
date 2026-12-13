/**
 * Fase 353 — kontrak adapter Windows Credential Manager untuk kunci audit NAS.
 * Implementasi Win32 CredReadW/CredWriteW wajib disediakan executable host.
 * Native bridge harus menyalin CREDENTIALW.CredentialBlob lalu memanggil CredFree.
 */
import { buatPenyediaKunciArsipAuditOS, type PenyimpananRahasiaOS } from './audit-paket-nas-key-provider';
import type { KunciArsipAuditNAS } from './audit-paket-nas-crypto';

export interface KredensialWindowsGeneric {
  jenis: 'generic';
  blob: Uint8Array;
}

/** Binding native wajib mengimplementasikan CredReadW/CredWriteW dan CredFree. */
export interface WindowsCredentialManagerNative {
  baca(target: string): Promise<KredensialWindowsGeneric | null>;
  tulis(target: string, blob: Uint8Array, persistensi: 'enterprise' | 'local-machine' | 'session'): Promise<void>;
}

export interface OpsiCredentialManagerWindows {
  native: WindowsCredentialManagerNative;
  platform?: string;
  persistensi?: 'enterprise' | 'local-machine' | 'session';
}

const AWAL_TARGET = 'NusantaraOS/NASAudit/';
const TARGET_AKTIF = AWAL_TARGET + 'active';
const ID_VALID = /^[a-zA-Z0-9._-]{1,80}$/;
const BATAS_BLOB = 2560;

function salinBlob(blob: Uint8Array): Uint8Array {
  if (!(blob instanceof Uint8Array) || blob.byteLength < 1 || blob.byteLength > BATAS_BLOB) {
    throw new Error('Credential Blob Windows memiliki ukuran yang tidak valid.');
  }
  return new Uint8Array(blob);
}

function validasiNative(native: WindowsCredentialManagerNative): void {
  if (!native || typeof native.baca !== 'function' || typeof native.tulis !== 'function') {
    throw new Error('Binding native Windows Credential Manager belum dikonfigurasi.');
  }
}

export function buatPenyimpananRahasiaWindowsCredentialManager(
  opsi: OpsiCredentialManagerWindows,
): PenyimpananRahasiaOS {
  if ((opsi.platform ?? process.platform) !== 'win32') {
    throw new Error('Windows Credential Manager hanya tersedia pada Windows.');
  }
  validasiNative(opsi.native);
  const persistensi = opsi.persistensi ?? 'local-machine';

  async function baca(target: string): Promise<Uint8Array | null> {
    const item = await opsi.native.baca(target);
    if (item === null) return null;
    if (!item || item.jenis !== 'generic') {
      throw new Error('Jenis kredensial Windows tidak sesuai.');
    }
    try {
      return salinBlob(item.blob);
    } finally {
      item.blob.fill(0);
    }
  }

  async function ambilKunci(id: string): Promise<KunciArsipAuditNAS | null> {
    if (typeof id !== 'string' || !ID_VALID.test(id)) {
      throw new Error('ID kunci arsip tidak valid.');
    }
    const blob = await baca(AWAL_TARGET + 'key/' + id);
    if (!blob) return null;
    if (blob.byteLength !== 32) {
      blob.fill(0);
      throw new Error('Credential Blob kunci arsip harus tepat 32 byte AES-256.');
    }
    const kunci = new Uint8Array(blob);
    blob.fill(0);
    return { id, kunci };
  }

  return {
    async ambilKunciAktif(): Promise<KunciArsipAuditNAS> {
      const blob = await baca(TARGET_AKTIF);
      if (!blob) throw new Error('Penunjuk kunci aktif tidak ditemukan di Windows Credential Manager.');
      let id: string;
      try {
        id = new TextDecoder('utf-8', { fatal: true }).decode(blob);
      } finally {
        blob.fill(0);
      }
      if (!ID_VALID.test(id)) throw new Error('Penunjuk kunci aktif Windows tidak valid.');
      const kunci = await ambilKunci(id);
      if (!kunci) throw new Error('Kunci aktif tidak ditemukan di Windows Credential Manager.');
      return kunci;
    },
    ambilKunci,
  };
}

/**
 * Provisioning hanya untuk host/admin tepercaya. Rahasia dikirim langsung ke
 * binding native; jangan pernah meneruskannya melalui renderer atau log.
 */
export async function simpanKunciArsipAuditWindows(
  opsi: OpsiCredentialManagerWindows,
  id: string,
  kunci: Uint8Array,
  aktif = false,
): Promise<void> {
  if ((opsi.platform ?? process.platform) !== 'win32') {
    throw new Error('Windows Credential Manager hanya tersedia pada Windows.');
  }
  validasiNative(opsi.native);
  if (!ID_VALID.test(id) || !(kunci instanceof Uint8Array) || kunci.byteLength !== 32) {
    throw new Error('ID atau material kunci AES-256 tidak valid.');
  }
  const keyCopy = new Uint8Array(kunci);
  try {
    await opsi.native.tulis(AWAL_TARGET + 'key/' + id, keyCopy, opsi.persistensi ?? 'local-machine');
    if (aktif) {
      const pointer = new TextEncoder().encode(id);
      try {
        await opsi.native.tulis(TARGET_AKTIF, pointer, opsi.persistensi ?? 'local-machine');
      } finally {
        pointer.fill(0);
      }
    }
  } finally {
    keyCopy.fill(0);
  }
}

/** Provider siap-injeksi ke DependensiHostPaketNAS. */
export function buatProviderKunciArsipAuditWindows(opsi: OpsiCredentialManagerWindows) {
  return buatPenyediaKunciArsipAuditOS(buatPenyimpananRahasiaWindowsCredentialManager(opsi));
}
