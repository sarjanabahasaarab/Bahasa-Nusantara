/**
 * Fase 380 — komposisi kontrak Host API NUSANTARA versi 1.
 *
 * Factory ini menghasilkan satu objek yang dapat diberikan oleh proses host
 * tepercaya kepada mekanisme preload/IPC platform. Modul ini sengaja tidak
 * mengimpor Electron, Node IPC, atau API browser sehingga tidak mengasumsikan
 * runtime desktop tertentu.
 */
import {
  buatHostInventarisAplikasi,
  type LayananInventarisAplikasiHost,
  type OpsiHostInventarisAplikasi,
} from './aplikasi/host-inventaris-aplikasi';

export interface OpsiKomposisiHostAPIv1 {
  aplikasi?: OpsiHostInventarisAplikasi;
  /** Modul host yang telah dibuat dan diamankan oleh executable tepercaya. */
  pengaturan?: object;
  /** Modul NAS yang telah dibuat dan diamankan oleh executable tepercaya. */
  nas?: object;
  /** Layanan keamanan akun/perangkat yang memakai identitas sesi terverifikasi host. */
  keamanan?: object;
}

export interface HostAPIv1 {
  readonly versiApi: 1;
  readonly aplikasi: LayananInventarisAplikasiHost;
  readonly pengaturan?: object;
  readonly nas?: object;
  readonly keamanan?: object;
}

/**
 * Menggabungkan layanan host menjadi satu kontrak API v1.
 * Aplikasi selalu tersedia; layanan lain hanya diterbitkan bila diinjeksi.
 * Tidak ada fungsi yang menerima perintah shell atau jalur dari renderer.
 */
export function buatHostAPIv1(opsi: OpsiKomposisiHostAPIv1 = {}): HostAPIv1 {
  const inventaris = buatHostInventarisAplikasi(opsi.aplikasi);
  return Object.freeze({
    versiApi: 1 as const,
    aplikasi: Object.freeze(inventaris.aplikasi),
    ...(opsi.pengaturan ? { pengaturan: opsi.pengaturan } : {}),
    ...(opsi.nas ? { nas: opsi.nas } : {}),
    ...(opsi.keamanan ? { keamanan: opsi.keamanan } : {}),
  });
}
