/**
 * Fase 355 — pemilih provider kunci audit NAS lintas platform.
 * Tidak membuat fallback penyimpanan; status siap hanya setelah lookup kunci aktif
 * berhasil dan salinan uji dibersihkan dari memori.
 */
import type { KunciArsipAuditNAS } from './audit-paket-nas-crypto';
import { buatProviderKunciArsipAuditLinux, type OpsiSecretServiceLinux } from './audit-paket-nas-secret-service-linux';
import { buatProviderKunciArsipAuditWindows, type OpsiCredentialManagerWindows } from './audit-paket-nas-credential-manager-windows';
import { buatProviderKunciArsipAuditMacOS, type OpsiKeychainMacOS } from './audit-paket-nas-keychain-macos';

export type StatusKesiapanKunciNAS = 'siap' | 'binding_tidak_tersedia' | 'keychain_tidak_dapat_diakses' | 'tidak_didukung';
export interface OpsiProviderKunciLintasPlatform {
  platform?: string;
  linux?: OpsiSecretServiceLinux;
  windows?: OpsiCredentialManagerWindows;
  macos?: OpsiKeychainMacOS;
}
export interface ProviderKunciLintasPlatformNAS {
  platform: string;
  statusKonfigurasi: 'siap' | 'binding_tidak_tersedia' | 'tidak_didukung';
  penyedia: ((idKunci?: string) => Promise<KunciArsipAuditNAS>) | null;
  periksaKesiapan(): Promise<StatusKesiapanKunciNAS>;
}

/** Memilih adapter berdasarkan platform executable host, bukan renderer. */
export function buatProviderKunciArsipAuditLintasPlatform(
  opsi: OpsiProviderKunciLintasPlatform = {},
): ProviderKunciLintasPlatformNAS {
  const platform = opsi.platform ?? process.platform;
  let penyedia: ((idKunci?: string) => Promise<KunciArsipAuditNAS>) | null = null;
  let statusKonfigurasi: ProviderKunciLintasPlatformNAS['statusKonfigurasi'] = 'binding_tidak_tersedia';

  try {
    if (platform === 'linux') {
      penyedia = buatProviderKunciArsipAuditLinux({ ...opsi.linux, platform: 'linux' });
      statusKonfigurasi = 'siap';
    } else if (platform === 'win32') {
      if (opsi.windows?.native) {
        penyedia = buatProviderKunciArsipAuditWindows({ ...opsi.windows, platform: 'win32' });
        statusKonfigurasi = 'siap';
      }
    } else if (platform === 'darwin') {
      if (opsi.macos?.native) {
        penyedia = buatProviderKunciArsipAuditMacOS({ ...opsi.macos, platform: 'darwin' });
        statusKonfigurasi = 'siap';
      }
    } else {
      statusKonfigurasi = 'tidak_didukung';
    }
  } catch {
    statusKonfigurasi = 'binding_tidak_tersedia';
    penyedia = null;
  }

  return {
    platform,
    statusKonfigurasi,
    penyedia,
    async periksaKesiapan(): Promise<StatusKesiapanKunciNAS> {
      if (!penyedia) return statusKonfigurasi;
      let hasil: KunciArsipAuditNAS | null = null;
      try {
        hasil = await penyedia();
        if (!hasil || typeof hasil.id !== 'string' ||
            !(hasil.kunci instanceof Uint8Array) || hasil.kunci.byteLength !== 32) {
          return 'keychain_tidak_dapat_diakses';
        }
        return 'siap';
      } catch {
        return 'keychain_tidak_dapat_diakses';
      } finally {
        hasil?.kunci?.fill(0);
      }
    },
  };
}
