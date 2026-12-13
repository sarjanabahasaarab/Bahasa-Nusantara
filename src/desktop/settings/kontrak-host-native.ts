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
export interface JembatanKeamananPerangkatV1 {
  daftar(): Promise<unknown>;
  cabutPerangkat(idPerangkat: string): Promise<unknown>;
  cabutPerangkatLain(): Promise<unknown>;
}
export interface KontrakHostNativeV1 {
  readonly versiApi: 1;
  readonly aplikasi?: JembatanAplikasiNativeV1;
  readonly pengaturan?: JembatanPengaturanNativeV1;
  readonly nas?: object;
  readonly keamanan?: JembatanKeamananPerangkatV1;
  /** Status keamanan dari proses host; tanpa status operasi sensitif harus dikunci. */
  readonly status?: () => Promise<unknown>;
}
declare global {
  interface Window {
    nusantaraNative?: KontrakHostNativeV1;
  }
}
