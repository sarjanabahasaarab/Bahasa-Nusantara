/**
 * Fase 381 — kontrak bersama untuk API host native NUSANTARA.
 * Hanya proses host tepercaya yang boleh menyediakan implementasi API ini.
 */
export interface JembatanAplikasiNativeV1 { listar(): Promise<unknown>; }

export interface JembatanPengaturanNativeV1 {
  bacaKapabilitas(): Promise<unknown>;
  baca(kunci: string): Promise<unknown>;
  terapkan(kunci: string, nilai: boolean | number | string): Promise<unknown>;
  berlangganan?(pendengar: (perubahan: unknown) => void): () => void;
}

export interface JembatanKeamananPerangkatV1 {
  daftar(): Promise<unknown>;
  cabutPerangkat(idPerangkat: string): Promise<unknown>;
  cabutPerangkatLain(): Promise<unknown>;
}

export interface JembatanInventarisPerangkatV1 {
  bacaInventaris(): Promise<unknown>;
}

export interface JembatanPerangkatLunakV1 {
  bacaInventaris(): Promise<unknown>;
  bacaLayanan(): Promise<unknown>;
}

export interface JembatanJaringanV1 {
  bacaStatus(): Promise<unknown>;
  atur?(fitur: 'wifi' | 'bluetooth', aktif: boolean): Promise<unknown>;
}

export interface JembatanInformasiSistemV1 {
  baca(): Promise<unknown>;
}

export interface JembatanPengelolaAplikasiV1 {
  bacaAdapterTersedia(): Promise<unknown>;
}

export interface JembatanAplikasiBawaanV1 {
  bacaAsosiasi(): Promise<unknown>;
  aturAsosiasi(data: { jenis: string; idAplikasi: string }): Promise<unknown>;
  daftarAplikasiTersedia(jenis: string): Promise<unknown>;
}

export interface JembatanIzinAplikasiV1 {
  bacaInventaris(): Promise<unknown>;
  atur(data: { idAplikasi: string; izin: string; diizinkan: boolean }): Promise<unknown>;
}

export interface JembatanPengelolaBerkasV1 {
  bacaDirektori(jalur: string): Promise<unknown>;
  bukaDengan(jalur: string): Promise<unknown>;
}

import type { LayananSistemNusantaraV1 } from './kontrak-layanan-sistem-nusantara-v1';

export interface KontrakHostNativeV1 {
  versiApi: 1;
  /** API layanan OS netral-host; tidak boleh berupa shim perintah shell renderer. */
  layananSistem?: LayananSistemNusantaraV1;
  aplikasi?: JembatanAplikasiNativeV1;
  pengaturan?: JembatanPengaturanNativeV1;
  keamanan?: JembatanKeamananPerangkatV1;
  perangkat?: JembatanInventarisPerangkatV1;
  perangkatLunak?: JembatanPerangkatLunakV1;
  jaringan?: JembatanJaringanV1;
  informasiSistem?: JembatanInformasiSistemV1;
  pengelolaAplikasi?: JembatanPengelolaAplikasiV1;
  aplikasiBawaan?: JembatanAplikasiBawaanV1;
  izinAplikasi?: JembatanIzinAplikasiV1;
  pengelolaBerkas?: JembatanPengelolaBerkasV1;
  status?: () => Promise<unknown>;
}

declare global {
  interface Window { nusantaraNative?: KontrakHostNativeV1; }
}
