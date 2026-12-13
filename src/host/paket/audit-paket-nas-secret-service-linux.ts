/**
 * Fase 352 — adapter Linux Secret Service melalui secret-tool (libsecret).
 *
 * Semua pemanggilan memakai spawnSync dengan argumen terpisah (tanpa shell).
 * Nilai rahasia dikirim lewat stdin / diterima lewat stdout, bukan argumen CLI.
 * Adapter hanya membaca item yang telah diprovisikan; tidak membuat kunci otomatis.
 */
import { spawnSync } from 'node:child_process';
import type { PenyimpananRahasiaOS } from './audit-paket-nas-key-provider';
import type { KunciArsipAuditNAS } from './audit-paket-nas-crypto';

export interface HasilPerintahSecretTool {
  status: number | null;
  stdout: string;
  stderr?: string;
  error?: Error;
}
export type JalankanSecretTool = (argumen: string[]) => HasilPerintahSecretTool;

export interface OpsiSecretServiceLinux {
  jalankan?: JalankanSecretTool;
  platform?: string;
  perintah?: string;
  batasWaktuMs?: number;
}

const APLIKASI = 'nusantara-os';
const TUJUAN_AKTIF = 'nas-audit-active';
const TUJUAN_KUNCI = 'nas-audit-key';
const ID_VALID = /^[a-zA-Z0-9._-]{1,80}$/;

function jalankanNative(perintah: string, batasWaktuMs: number): JalankanSecretTool {
  return (argumen) => {
    const hasil = spawnSync(perintah, argumen, {
      encoding: 'utf8',
      input: undefined,
      timeout: batasWaktuMs,
      maxBuffer: 4096,
      windowsHide: true,
      shell: false,
    });
    return {
      status: hasil.status,
      stdout: typeof hasil.stdout === 'string' ? hasil.stdout : '',
      stderr: typeof hasil.stderr === 'string' ? hasil.stderr : '',
      error: hasil.error,
    };
  };
}

function validasiHasil(hasil: HasilPerintahSecretTool): string {
  if (hasil.error || hasil.status !== 0 || typeof hasil.stdout !== 'string') {
    // Jangan teruskan stderr: beberapa implementasi eksternal dapat menyertakan data sensitif.
    throw new Error('Linux Secret Service tidak tersedia, terkunci, atau menolak permintaan.');
  }
  return hasil.stdout.trim();
}

function argumenLookup(tujuan: string, id?: string): string[] {
  const args = ['lookup', 'application', APLIKASI, 'purpose', tujuan];
  if (id !== undefined) args.push('key-id', id);
  return args;
}

export function buatPenyimpananRahasiaLinuxSecretService(
  opsi: OpsiSecretServiceLinux = {},
): PenyimpananRahasiaOS {
  const platform = opsi.platform ?? process.platform;
  if (platform !== 'linux') {
    throw new Error('Adapter Secret Service ini hanya tersedia pada Linux.');
  }
  const perintah = opsi.perintah ?? 'secret-tool';
  if (!/^[a-zA-Z0-9._/-]{1,200}$/.test(perintah)) {
    throw new Error('Lokasi executable secret-tool tidak valid.');
  }
  const batasWaktuMs = opsi.batasWaktuMs ?? 5000;
  if (!Number.isInteger(batasWaktuMs) || batasWaktuMs < 100 || batasWaktuMs > 30000) {
    throw new Error('Batas waktu Secret Service harus 100–30000 ms.');
  }
  const jalankan = opsi.jalankan ?? jalankanNative(perintah, batasWaktuMs);

  function lookup(args: string[]): string {
    return validasiHasil(jalankan(args));
  }

  async function ambilKunci(id: string): Promise<KunciArsipAuditNAS | null> {
      if (typeof id !== 'string' || !ID_VALID.test(id)) {
        throw new Error('ID kunci arsip tidak valid.');
      }
      const hasil = jalankan(argumenLookup(TUJUAN_KUNCI, id));
      // secret-tool mengembalikan exit code 1 untuk item yang tidak ditemukan.
      if (!hasil.error && hasil.status === 1 && !hasil.stdout.trim()) return null;
      const encoded = validasiHasil(hasil);
      if (!encoded) return null;
      if (!/^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$/.test(encoded)) {
        throw new Error('Material kunci di Secret Service bukan Base64 kanonis.');
      }
      const bytes = Buffer.from(encoded, 'base64');
      if (bytes.length !== 32 || bytes.toString('base64') !== encoded) {
        bytes.fill(0);
        throw new Error('Material kunci di Secret Service bukan kunci AES-256 32-byte.');
      }
      return { id, kunci: new Uint8Array(bytes) };
  }

  return {
    async ambilKunciAktif(): Promise<KunciArsipAuditNAS> {
      const id = lookup(argumenLookup(TUJUAN_AKTIF));
      if (!ID_VALID.test(id)) throw new Error('Penunjuk kunci aktif di Secret Service tidak valid.');
      return this.ambilKunci(id).then((k) => {
        if (!k) throw new Error('Kunci aktif tidak ditemukan di Secret Service.');
        return k;
      });
    },
    ambilKunci, Fase 352 — adapter Linux Secret Service melalui secret-tool (libsecret).
 *
 * Semua pemanggilan memakai spawnSync dengan argumen terpisah (tanpa shell).
 * Nilai rahasia dikirim lewat stdin / diterima lewat stdout, bukan argumen CLI.
 * Adapter hanya membaca item yang telah diprovisikan; tidak membuat kunci otomatis.
 */
import { spawnSync } from 'node:child_process';
import type { PenyimpananRahasiaOS } from './audit-paket-nas-key-provider';
import type { KunciArsipAuditNAS } from './audit-paket-nas-crypto';

export interface HasilPerintahSecretTool {
  status: number | null;
  stdout: string;
  stderr?: string;
  error?: Error;
}
export type JalankanSecretTool = (argumen: string[]) => HasilPerintahSecretTool;

export interface OpsiSecretServiceLinux {
  jalankan?: JalankanSecretTool;
  platform?: string;
  perintah?: string;
  batasWaktuMs?: number;
}

const APLIKASI = 'nusantara-os';
const TUJUAN_AKTIF = 'nas-audit-active';
const TUJUAN_KUNCI = 'nas-audit-key';
const ID_VALID = /^[a-zA-Z0-9._-]{1,80}$/;

function jalankanNative(perintah: string, batasWaktuMs: number): JalankanSecretTool {
  return (argumen) => {
    const hasil = spawnSync(perintah, argumen, {
      encoding: 'utf8',
      input: undefined,
      timeout: batasWaktuMs,
      maxBuffer: 4096,
      windowsHide: true,
      shell: false,
    });
    return {
      status: hasil.status,
      stdout: typeof hasil.stdout === 'string' ? hasil.stdout : '',
      stderr: typeof hasil.stderr === 'string' ? hasil.stderr : '',
      error: hasil.error,
    };
  };
}

function validasiHasil(hasil: HasilPerintahSecretTool): string {
  if (hasil.error || hasil.status !== 0 || typeof hasil.stdout !== 'string') {
    // Jangan teruskan stderr: beberapa implementasi eksternal dapat menyertakan data sensitif.
    throw new Error('Linux Secret Service tidak tersedia, terkunci, atau menolak permintaan.');
  }
  return hasil.stdout.trim();
}

function argumenLookup(tujuan: string, id?: string): string[] {
  const args = ['lookup', 'application', APLIKASI, 'purpose', tujuan];
  if (id !== undefined) args.push('key-id', id);
  return args;
}

export function buatPenyimpananRahasiaLinuxSecretService(
  opsi: OpsiSecretServiceLinux = {},
): PenyimpananRahasiaOS {
  const platform = opsi.platform ?? process.platform;
  if (platform !== 'linux') {
    throw new Error('Adapter Secret Service ini hanya tersedia pada Linux.');
  }
  const perintah = opsi.perintah ?? 'secret-tool';
  if (!/^[a-zA-Z0-9._/-]{1,200}$/.test(perintah)) {
    throw new Error('Lokasi executable secret-tool tidak valid.');
  }
  const batasWaktuMs = opsi.batasWaktuMs ?? 5000;
  if (!Number.isInteger(batasWaktuMs) || batasWaktuMs < 100 || batasWaktuMs > 30000) {
    throw new Error('Batas waktu Secret Service harus 100–30000 ms.');
  }
  const jalankan = opsi.jalankan ?? jalankanNative(perintah, batasWaktuMs);

  function lookup(args: string[]): string {
    return validasiHasil(jalankan(args));
  }

  async function ambilKunci(id: string): Promise<KunciArsipAuditNAS | null> {
      if (typeof id !== 'string' || !ID_VALID.test(id)) {
        throw new Error('ID kunci arsip tidak valid.');
      }
      const hasil = jalankan(argumenLookup(TUJUAN_KUNCI, id));
      // secret-tool mengembalikan exit code 1 untuk item yang tidak ditemukan.
      if (!hasil.error && hasil.status === 1 && !hasil.stdout.trim()) return null;
      const encoded = validasiHasil(hasil);
      if (!encoded) return null;
      if (!/^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$/.test(encoded)) {
        throw new Error('Material kunci di Secret Service bukan Base64 kanonis.');
      }
      const bytes = Buffer.from(encoded, 'base64');
      if (bytes.length !== 32 || bytes.toString('base64') !== encoded) {
        bytes.fill(0);
        throw new Error('Material kunci di Secret Service bukan kunci AES-256 32-byte.');
      }
      return { id, kunci: new Uint8Array(bytes) };
  }

  return {
    async ambilKunciAktif(): Promise<KunciArsipAuditNAS> {
      const id = lookup(argumenLookup(TUJUAN_AKTIF));
      if (!ID_VALID.test(id)) throw new Error('Penunjuk kunci aktif di Secret Service tidak valid.');
      return this.ambilKunci(id).then((k) => {
        if (!k) throw new Error('Kunci aktif tidak ditemukan di Secret Service.');
        return k;
      });
    },
    async ambilKunci(id: string): Promise<KunciArsipAuditNAS | null> {
      if (typeof id !== 'string' || !ID_VALID.test(id)) {
        throw new Error('ID kunci arsip tidak valid.');
      }
      // secret-tool memakai pasangan atribut; ID dan rahasia tidak pernah menjadi argumen.
      const encoded = lookup(argumenLookup(TUJUAN_KUNCI, id));
      if (!encoded) return null;
      if (!/^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$/.test(encoded)) {
        throw new Error('Material kunci di Secret Service bukan Base64 kanonis.');
      }
      const bytes = Buffer.from(encoded, 'base64');
      if (bytes.length !== 32 || bytes.toString('base64') !== encoded) {
        bytes.fill(0);
        throw new Error('Material kunci di Secret Service bukan kunci AES-256 32-byte.');
      }
      return { id, kunci: new Uint8Array(bytes) };
    },
  };
}
