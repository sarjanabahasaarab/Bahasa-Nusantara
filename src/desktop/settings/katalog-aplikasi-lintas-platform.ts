/**
 * Fase 402 — katalog lintas platform untuk Manajemen Aplikasi.
 * Klasifikasi ini hanya metadata; bukan bukti bahwa runtime/installer tersedia.
 */
import type { AplikasiTerpasangDesktop } from './layanan-manajemen-aplikasi';

export type PlatformAsalAplikasi = 'linux' | 'windows' | 'macos' | 'android' | 'nusantara' | 'tidak-diketahui';
export type FormatPaketAplikasi = 'deb' | 'rpm' | 'flatpak' | 'snap' | 'appimage' | 'exe' | 'msi' | 'dmg' | 'pkg' | 'apk' | 'aab' | 'nas' | 'tidak-diketahui';
export type KesiapanRuntimeAplikasi = 'native-host' | 'runtime-kompatibilitas' | 'runtime-belum-tersedia' | 'tidak-diketahui';

export interface IdentitasLintasPlatformAplikasi {
  platformAsal: PlatformAsalAplikasi;
  formatPaket: FormatPaketAplikasi;
  sumberDistribusi: string;
  kesiapanRuntime: KesiapanRuntimeAplikasi;
  dapatDikelola: boolean;
  keterangan: string;
}

const FORMAT: Array<{ cocok: RegExp; format: FormatPaketAplikasi; platform: PlatformAsalAplikasi }> = [
  { cocok: /^(dpkg|debian|apt)$/i, format: 'deb', platform: 'linux' },
  { cocok: /^rpm$/i, format: 'rpm', platform: 'linux' },
  { cocok: /^flatpak$/i, format: 'flatpak', platform: 'linux' },
  { cocok: /^snap$/i, format: 'snap', platform: 'linux' },
  { cocok: /^appimage$/i, format: 'appimage', platform: 'linux' },
  { cocok: /^(exe)$/i, format: 'exe', platform: 'windows' },
  { cocok: /^(msi)$/i, format: 'msi', platform: 'windows' },
  { cocok: /^(dmg)$/i, format: 'dmg', platform: 'macos' },
  { cocok: /^(pkg)$/i, format: 'pkg', platform: 'macos' },
  { cocok: /^(apk)$/i, format: 'apk', platform: 'android' },
  { cocok: /^(aab)$/i, format: 'aab', platform: 'android' },
  { cocok: /^(nas)$/i, format: 'nas', platform: 'nusantara' },
];

function platformDariId(id: string): PlatformAsalAplikasi {
  const prefix = id.toLowerCase().split('.')[0];
  if (prefix === 'linux') return 'linux';
  if (prefix === 'windows') return 'windows';
  if (prefix === 'macos' || prefix === 'darwin') return 'macos';
  if (prefix === 'android') return 'android';
  if (prefix === 'nusantara' || prefix === 'nas') return 'nusantara';
  return 'tidak-diketahui';
}

/** Tidak menebak platform/format dari nama aplikasi; sumber tak dikenal tetap eksplisit. */
export function klasifikasikanAplikasiLintasPlatform(
  aplikasi: Pick<AplikasiTerpasangDesktop, 'id' | 'sumber'>,
): IdentitasLintasPlatformAplikasi {
  const sumber = aplikasi.sumber.trim().slice(0, 160);
  const kandidat = FORMAT.find(item => item.cocok.test(sumber));
  const platformId = platformDariId(aplikasi.id);
  const platformAsal = kandidat?.platform ?? platformId;
  const formatPaket = kandidat?.format ?? 'tidak-diketahui';
  const kesiapanRuntime: KesiapanRuntimeAplikasi =
    platformAsal === 'linux' ? 'native-host' :
    platformAsal === 'nusantara' ? 'native-host' :
    platformAsal === 'windows' || platformAsal === 'macos' || platformAsal === 'android'
      ? 'runtime-belum-tersedia' : 'tidak-diketahui';

  return {
    platformAsal,
    formatPaket,
    sumberDistribusi: sumber || 'Sumber tidak dilaporkan',
    kesiapanRuntime,
    // Inventaris saat ini hanya read-only. Klasifikasi tidak memberi hak install/uninstall.
    dapatDikelola: false,
    keterangan: platformAsal === 'tidak-diketahui'
      ? 'Asal aplikasi belum dapat dipastikan dari metadata host.'
      : kesiapanRuntime === 'runtime-belum-tersedia'
        ? 'Asal teridentifikasi, tetapi runtime kompatibilitas belum tersedia pada host ini.'
        : 'Asal aplikasi teridentifikasi; operasi perubahan tetap mengikuti kemampuan host dan izin keamanan.',
  };
}

export function labelPlatformAplikasi(platform: PlatformAsalAplikasi): string {
  const label: Record<PlatformAsalAplikasi, string> = {
    linux: 'Linux', windows: 'Windows', macos: 'macOS', android: 'Android',
    nusantara: 'NUSANTARA OS', 'tidak-diketahui': 'Tidak diketahui',
  };
  return label[platform];
}
