/**
 * Fase 381 — kontrak bersama untuk API host native NUSANTARA.
 * Hanya proses host tepercaya yang boleh menyediakan implementasi API ini.
 */
export interface JembatanAplikasiNativeV1 {
  listar(): Promise<unknown>;
}
export interface JembatanPengaturanNativeV1 {
  bacaKapabilitas(): Promise<unknown>;
  baca(kunci: string): Promise<unknown>;
  terapkan(kunci: string, nilai: boolean | number | string): Promise<unknown>;
  berlangganan?(pendengar: (perubahan: unknown) => void): () => void;
}
export interface JembatanInformasiSistemNativeV1 {
  /** Mengembalikan inventaris identitas OS, perangkat keras, dan perangkat lunak. */
  baca(): Promise<unknown>;
}
export interface JembatanPengelolaBerkasNativeV1 {
  /** Membaca direktori aktual dari VFS/host; tidak boleh mengembalikan contoh UI. */
  bacaDirektori(jalur: string): Promise<unknown>;
  /** Membuka berkas memakai asosiasi bawaan yang diverifikasi host. */
  bukaDengan(jalur: string): Promise<unknown>;
}
export interface JembatanAplikasiBawaanNativeV1 {
  /** Membaca asosiasi jenis berkas/protokol ke aplikasi bawaan yang tersedia. */
  bacaAsosiasi(): Promise<unknown>;
  /** Mengubah asosiasi; host wajib memastikan aplikasi terpasang dan diizinkan. */
  aturAsosiasi(input: { jenis: string; idAplikasi: string }): Promise<unknown>;
}
export interface JembatanIzinAplikasiNativeV1 {
  /** Membaca izin yang benar-benar diterapkan oleh host untuk seluruh aplikasi. */
  bacaInventaris(): Promise<unknown>;
  /** Mengubah satu izin; host wajib meminta otorisasi dan mencatat audit secara atomik. */
  atur(input: { idAplikasi: string; izin: string; diizinkan: boolean }): Promise<unknown>;
}
export interface JembatanPerangkatLunakNativeV1 {
  /** Inventaris komponen perangkat lunak sistem dan runtime. */
  bacaInventaris(): Promise<unknown>;
  /** Inventaris layanan; tidak menjalankan perubahan status. */
  bacaLayanan(): Promise<unknown>;
}
export interface JembatanPerangkatNativeV1 {
  /** Inventaris perangkat keras yang benar-benar dideteksi kernel/host. */
  bacaInventaris(): Promise<unknown>;
}
export interface JembatanJaringanNativeV1 {
  bacaStatus(): Promise<unknown>;
  atur(kunci: 'wifi' | 'bluetooth', aktif: boolean): Promise<unknown>;
}
export interface KontrakHostNativeV1 {
  readonly versiApi: 1;
  readonly aplikasi?: JembatanAplikasiNativeV1;
  readonly pengaturan?: JembatanPengaturanNativeV1;
  readonly informasiSistem?: JembatanInformasiSistemNativeV1;
  readonly jaringan?: JembatanJaringanNativeV1;
  readonly perangkat?: JembatanPerangkatNativeV1;
  readonly perangkatLunak?: JembatanPerangkatLunakNativeV1;
  readonly izinAplikasi?: JembatanIzinAplikasiNativeV1;
  readonly aplikasiBawaan?: JembatanAplikasiBawaanNativeV1;
  readonly pengelolaBerkas?: JembatanPengelolaBerkasNativeV1;
  readonly nas?: object;
  /** Status keamanan dari proses host; tanpa status operasi sensitif harus dikunci. */
  readonly status?: () => Promise<unknown>;
}
declare global {
  interface Window {
    nusantaraNative?: KontrakHostNativeV1;
  }
}
