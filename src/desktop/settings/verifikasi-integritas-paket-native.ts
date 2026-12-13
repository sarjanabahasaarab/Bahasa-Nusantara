/**
 * Fase 407 — validasi bukti integritas paket dari host native.
 * Modul ini tidak menghitung hash dan tidak memasang paket. Ia hanya menerima
 * attestation dari host tepercaya lalu membandingkannya dengan manifest.
 */
import type { ManifestPaketTerpadu } from './mesin-pemasangan-terpadu';

export interface BuktiIntegritasNative {
  sumber: 'host-native';
  berkasDipilihNative: true;
  ukuranByte: number;
  sha256: string;
}
export interface HasilVerifikasiIntegritas {
  valid: boolean;
  alasan: string[];
  ukuranByteTerverifikasi: number | null;
  sha256Terverifikasi: string | null;
}
const SHA256 = /^[a-f0-9]{64}$/i;
const BATAS_BYTE = 4 * 1024 * 1024 * 1024;

/** Menolak bukti renderer, ukuran/hash berbeda, dan nilai di luar batas. */
export function verifikasiBuktiIntegritasNative(
  manifest: ManifestPaketTerpadu,
  bukti: BuktiIntegritasNative | null | undefined,
): HasilVerifikasiIntegritas {
  const alasan: string[] = [];
  if (!manifest || typeof manifest !== 'object') {
    alasan.push('Manifest paket tidak tersedia.');
  } else {
    if (!Number.isSafeInteger(manifest.ukuranByte) || manifest.ukuranByte <= 0 || manifest.ukuranByte > BATAS_BYTE)
      alasan.push('Ukuran pada manifest tidak valid.');
    if (typeof manifest.sha256 !== 'string' || !SHA256.test(manifest.sha256))
      alasan.push('SHA-256 pada manifest tidak valid.');
  }
  if (!bukti || typeof bukti !== 'object') {
    alasan.push('Bukti integritas dari host native tidak tersedia.');
  } else {
    if (bukti.sumber !== 'host-native' || bukti.berkasDipilihNative !== true)
      alasan.push('Bukti harus berasal dari pemilih berkas dan host native.');
    if (!Number.isSafeInteger(bukti.ukuranByte) || bukti.ukuranByte <= 0 || bukti.ukuranByte > BATAS_BYTE)
      alasan.push('Ukuran berkas hasil pemeriksaan native tidak valid.');
    if (typeof bukti.sha256 !== 'string' || !SHA256.test(bukti.sha256))
      alasan.push('Hash hasil pemeriksaan native bukan SHA-256 yang valid.');
    if (manifest && Number.isSafeInteger(manifest.ukuranByte) && bukti.ukuranByte !== manifest.ukuranByte)
      alasan.push('Ukuran berkas tidak cocok dengan manifest.');
    if (manifest && typeof manifest.sha256 === 'string' && SHA256.test(manifest.sha256) &&
        typeof bukti.sha256 === 'string' && SHA256.test(bukti.sha256) &&
        bukti.sha256.toLowerCase() !== manifest.sha256.toLowerCase())
      alasan.push('Hash SHA-256 berkas tidak cocok dengan manifest.');
  }
  return {
    valid: alasan.length === 0,
    alasan,
    ukuranByteTerverifikasi: bukti && Number.isSafeInteger(bukti.ukuranByte) ? bukti.ukuranByte : null,
    sha256Terverifikasi: bukti && typeof bukti.sha256 === 'string' && SHA256.test(bukti.sha256) ? bukti.sha256.toLowerCase() : null,
  };
}
