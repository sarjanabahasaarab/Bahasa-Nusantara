/**
 * Fase 406 — adapter pratinjau paket Linux.
 * Menghasilkan rencana aman; tidak menjalankan package manager atau mengubah sistem.
 */
import type { FormatPaketAplikasi } from './katalog-aplikasi-lintas-platform';
import type { ManifestPaketTerpadu } from './mesin-pemasangan-terpadu';

export type FormatLinuxPratinjau = Extract<FormatPaketAplikasi, 'deb' | 'rpm' | 'flatpak' | 'snap' | 'appimage'>;
export interface RencanaPaketLinux {
  berhasil: boolean;
  format: FormatPaketAplikasi;
  adapter: string | null;
  executable: string | null;
  argv: string[];
  dapatDieksekusi: false;
  mode: 'pratinjau-saja' | 'tidak-didukung';
  alasan: string[];
}
const ID_PAKET = /^[a-zA-Z0-9][a-zA-Z0-9.+:_-]{0,159}$/;
const FLATPAK_ID = /^[A-Za-z0-9_-]+(?:\.[A-Za-z0-9_-]+)+$/;
function rencanaGagal(format: FormatPaketAplikasi, alasan: string): RencanaPaketLinux {
  return { berhasil: false, format, adapter: null, executable: null, argv: [], dapatDieksekusi: false, mode: 'tidak-didukung', alasan: [alasan] };
}

/**
 * DEB/RPM hanya membuat simulasi. Flatpak/Snap/AppImage belum memiliki
 * sumber/tujuan yang cukup terikat sehingga sengaja belum dibuatkan argv.
 */
export function buatRencanaPratinjauLinux(paket: ManifestPaketTerpadu): RencanaPaketLinux {
  if (!paket || typeof paket !== 'object') return rencanaGagal('tidak-diketahui', 'Manifest paket tidak tersedia.');
  if (paket.platformTarget !== 'linux' || paket.platformAsal !== 'linux')
    return rencanaGagal(paket.format, 'Adapter ini hanya menerima paket Linux untuk host Linux.');
  if (paket.format === 'deb') {
    if (!ID_PAKET.test(paket.id)) return rencanaGagal(paket.format, 'Identitas paket DEB tidak valid.');
    return { berhasil: true, format: 'deb', adapter: 'apt', executable: '/usr/bin/apt-get',
      argv: ['--simulate', 'install', '--', paket.id], dapatDieksekusi: false, mode: 'pratinjau-saja',
      alasan: ['Hanya rencana simulasi apt-get; host belum menjalankan perintah ini.', 'Pemasangan tetap memerlukan gerbang keamanan Fase 405 dan otorisasi native.'] };
  }
  if (paket.format === 'rpm') {
    if (!ID_PAKET.test(paket.id)) return rencanaGagal(paket.format, 'Identitas paket RPM tidak valid.');
    return { berhasil: true, format: 'rpm', adapter: 'dnf', executable: '/usr/bin/dnf',
      argv: ['install', '--assumeno', '--', paket.id], dapatDieksekusi: false, mode: 'pratinjau-saja',
      alasan: ['Hanya rencana tanpa persetujuan dnf; host belum menjalankan perintah ini.', 'Pemasangan tetap memerlukan gerbang keamanan Fase 405 dan otorisasi native.'] };
  }
  if (paket.format === 'flatpak') {
    if (!FLATPAK_ID.test(paket.id)) return rencanaGagal(paket.format, 'ID aplikasi Flatpak tidak valid.');
    return rencanaGagal(paket.format, 'Remote Flatpak tepercaya belum terikat pada manifest; pratinjau instalasi ditolak.');
  }
  if (paket.format === 'snap') {
    if (!ID_PAKET.test(paket.id)) return rencanaGagal(paket.format, 'Nama paket Snap tidak valid.');
    return rencanaGagal(paket.format, 'Sumber Snap dan kanal tepercaya belum terikat pada manifest; pratinjau instalasi ditolak.');
  }
  if (paket.format === 'appimage')
    return rencanaGagal(paket.format, 'AppImage memerlukan pemeriksaan berkas lokal, mount/isolasi, dan izin eksekusi; belum tersedia pada adapter ini.');
  return rencanaGagal(paket.format, 'Format paket bukan format Linux yang didukung adapter ini.');
}
