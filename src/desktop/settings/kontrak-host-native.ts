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

  readonly status?: () => Promise<unknown>;
}
declare global { interface Window { nusantaraNative?: KontrakHostNativeV1; } }
