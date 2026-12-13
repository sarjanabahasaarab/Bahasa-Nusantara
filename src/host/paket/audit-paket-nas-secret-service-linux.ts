/**
 * Fase 352 — adapter Linux Secret Service melalui secret-tool (libsecret).
 * Rahasia tidak pernah menjadi argumen proses; tidak ada shell atau fallback plaintext.
 */
import { spawnSync } from 'node:child_process';
import { buatPenyediaKunciArsipAuditOS, type PenyimpananRahasiaOS } from './audit-paket-nas-key-provider';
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
const BASE64_VALID = /^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$/;

function jalankanNative(perintah: string, batasWaktuMs: number): JalankanSecretTool {
  return (argumen) => {
    const hasil = spawnSync(perintah, argumen, {
      encoding: 'utf8', timeout: batasWaktuMs, maxBuffer: 4096,
      windowsHide: true, shell: false,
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
  if ((opsi.platform ?? process.platform) !== 'linux') {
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

  async function ambilKunci(id: string): Promise<KunciArsipAuditNAS | null> {
    if (typeof id !== 'string' || !ID_VALID.test(id)) {
      throw new Error('ID kunci arsip tidak valid.');
    }
    const hasil = jalankan(argumenLookup(TUJUAN_KUNCI, id));
    // secret-tool menggunakan exit code 1 saat item tidak ditemukan.
    if (!hasil.error && hasil.status === 1 && !hasil.stdout.trim()) return null;
    const encoded = validasiHasil(hasil);
    if (!BASE64_VALID.test(encoded)) {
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
      const id = validasiHasil(jalankan(argumenLookup(TUJUAN_AKTIF)));
      if (!ID_VALID.test(id)) throw new Error('Penunjuk kunci aktif di Secret Service tidak valid.');
      const kunci = await ambilKunci(id);
      if (!kunci) throw new Error('Kunci aktif tidak ditemukan di Secret Service.');
      return kunci;
    },
    ambilKunci,
  };
}

/** Provider siap-injeksi untuk DependensiHostPaketNAS. */
export function buatProviderKunciArsipAuditLinux(opsi: OpsiSecretServiceLinux = {}) {
  return buatPenyediaKunciArsipAuditOS(buatPenyimpananRahasiaLinuxSecretService(opsi));
}
