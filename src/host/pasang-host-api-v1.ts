/**
 * Fase 382 — bootstrap pemasangan Host API v1 ke objek jembatan renderer.
 *
 * Fungsi ini hanya boleh dipanggil oleh bootstrap/preload tepercaya. Ia tidak
 * membuat IPC, WebView, atau executable; ia memasang API yang telah disusun
 * host ke objek target yang disediakan runtime desktop.
 */
import type { HostAPIv1 } from './host-api-v1';

export type HasilPemasanganHostAPIv1 =
  | { berhasil: true; api: HostAPIv1 }
  | { berhasil: false; alasan: 'target_tidak_valid' | 'api_tidak_valid' | 'target_sudah_memiliki_jembatan' | 'pemasangan_gagal' };

export interface TargetJembatanHost {
  readonly nusantaraNative?: unknown;
}

/**
 * Memasang API secara atomik dan tidak dapat ditimpa.
 * Tidak pernah mengganti jembatan yang sudah ada dan tidak mengeksekusi
 * string/perintah yang berasal dari renderer.
 */
export function pasangHostAPIv1(
  target: object,
  api: HostAPIv1,
): HasilPemasanganHostAPIv1 {
  if (!target || (typeof target !== 'object' && typeof target !== 'function')) {
    return { berhasil: false, alasan: 'target_tidak_valid' };
  }
  if (!api || api.versiApi !== 1 || !api.aplikasi || typeof api.aplikasi.listar !== 'function') {
    return { berhasil: false, alasan: 'api_tidak_valid' };
  }
  if ('nusantaraNative' in target) {
    return { berhasil: false, alasan: 'target_sudah_memiliki_jembatan' };
  }
  try {
    Object.defineProperty(target, 'nusantaraNative', {
      value: api,
      enumerable: true,
      writable: false,
      configurable: false,
    });
    return { berhasil: true, api };
  } catch {
    return { berhasil: false, alasan: 'pemasangan_gagal' };
  }
}

/** Memeriksa bahwa jembatan yang terpasang tetap mengarah ke API yang sama. */
export function verifikasiHostAPIv1(target: TargetJembatanHost, api: HostAPIv1): boolean {
  return target.nusantaraNative === api && api.versiApi === 1;
}
