/**
 * Fase 405 — kontrak kebijakan mesin pemasangan aplikasi terpadu.
 * Modul ini hanya mengevaluasi kesiapan; tidak memasang, mengeksekusi, atau menghapus paket.
 */
import type { FormatPaketAplikasi, PlatformAsalAplikasi } from './katalog-aplikasi-lintas-platform';

export type PlatformHostPemasangan = 'linux' | 'windows' | 'macos' | 'android' | 'nusantara';
export interface ManifestPaketTerpadu {
  id: string;
  nama: string;
  platformAsal: PlatformAsalAplikasi;
  format: FormatPaketAplikasi;
  platformTarget: PlatformHostPemasangan;
  ukuranByte: number;
  sha256: string;
  sumber: string;
}
export interface BuktiKeamananPemasangan {
  adapterTersedia: boolean;
  sumberDipercaya: boolean;
  tandaTanganTerverifikasi: boolean;
  hashTerverifikasi: boolean;
  pemilihBerkasNative: boolean;
  administratorMenyetujui: boolean;
  direktoriTujuanTerlindungi: boolean;
  auditPersistenSiap: boolean;
  pemulihanSiap: boolean;
}
export interface HasilEvaluasiPemasangan {
  diizinkan: boolean;
  alasan: string[];
  platformHost: PlatformHostPemasangan;
  format: FormatPaketAplikasi;
}
const FORMAT_PLATFORM: Partial<Record<FormatPaketAplikasi, PlatformAsalAplikasi>> = {
  deb: 'linux', rpm: 'linux', flatpak: 'linux', snap: 'linux', appimage: 'linux',
  exe: 'windows', msi: 'windows', dmg: 'macos', pkg: 'macos',
  apk: 'android', aab: 'android', nas: 'nusantara',
};
const BATAS_PAKET_BYTE = 4 * 1024 * 1024 * 1024;
const SHA256_HEKSADESIMAL = /^[a-f0-9]{64}$/i;

/** Menghasilkan alasan penolakan deterministik; setiap prasyarat wajib bernilai true. */
export function evaluasiKelayakanPemasangan(
  paket: ManifestPaketTerpadu,
  bukti: BuktiKeamananPemasangan,
  platformHost: PlatformHostPemasangan,
): HasilEvaluasiPemasangan {
  const alasan: string[] = [];
  if (!paket || typeof paket !== 'object') alasan.push('Manifest paket tidak tersedia.');
  else {
    if (!/^[a-z0-9][a-z0-9._-]{0,119}$/i.test(paket.id)) alasan.push('ID paket tidak valid.');
    if (typeof paket.nama !== 'string' || !paket.nama.trim() || paket.nama.length > 160) alasan.push('Nama paket tidak valid.');
    if (!Number.isSafeInteger(paket.ukuranByte) || paket.ukuranByte <= 0 || paket.ukuranByte > BATAS_PAKET_BYTE) alasan.push('Ukuran paket di luar batas yang diizinkan.');
    if (typeof paket.sha256 !== 'string' || !SHA256_HEKSADESIMAL.test(paket.sha256)) alasan.push('Hash SHA-256 tidak valid.');
    if (typeof paket.sumber !== 'string' || !paket.sumber.trim() || paket.sumber.length > 512) alasan.push('Asal paket tidak valid.');
    if (paket.platformAsal === 'tidak-diketahui' || FORMAT_PLATFORM[paket.format] !== paket.platformAsal) alasan.push('Format paket tidak cocok dengan platform asal.');
    if (paket.platformTarget !== platformHost) alasan.push('Paket tidak ditujukan untuk platform host ini.');
    if (paket.format === 'aab' && platformHost === 'android') alasan.push('AAB bukan berkas pemasangan langsung; diperlukan proses distribusi Android yang sesuai.');
  }
  const wajib: Array<[keyof BuktiKeamananPemasangan, string]> = [
    ['adapterTersedia', 'Adapter pemasangan platform belum tersedia.'],
    ['sumberDipercaya', 'Sumber paket belum dipercaya.'],
    ['tandaTanganTerverifikasi', 'Tanda tangan paket belum terverifikasi.'],
    ['hashTerverifikasi', 'Integritas hash paket belum terverifikasi.'],
    ['pemilihBerkasNative', 'Pemilih berkas native tepercaya belum tersedia.'],
    ['administratorMenyetujui', 'Persetujuan administrator belum diberikan.'],
    ['direktoriTujuanTerlindungi', 'Direktori tujuan belum terlindungi.'],
    ['auditPersistenSiap', 'Audit persisten belum siap.'],
    ['pemulihanSiap', 'Mekanisme pemulihan/rollback belum siap.'],
  ];
  for (const [kunci, pesan] of wajib) {
    if (!bukti || bukti[kunci] !== true) alasan.push(pesan);
  }
  return { diizinkan: alasan.length === 0, alasan, platformHost, format: paket?.format ?? 'tidak-diketahui' };
}
