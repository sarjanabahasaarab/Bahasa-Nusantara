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
export interface JembatanInformasiSistemNativeV1 { baca(): Promise<unknown>; }
export interface JembatanPengelolaBerkasNativeV1 {
  bacaDirektori(jalur: string): Promise<unknown>;
  bukaDengan(jalur: string): Promise<unknown>;
}
export interface JembatanPengelolaAplikasiNativeV1 { bacaAdapterTersedia(): Promise<unknown>; }
export interface JembatanAplikasiBawaanNativeV1 {
  /** Opsional untuk kompatibilitas pembacaan asosiasi lama; wajib untuk pemilihan yang aman. */
  daftarAplikasiTersedia?(jenis: string): Promise<unknown>;
  bacaAsosiasi(): Promise<unknown>;
  aturAsosiasi(input: { jenis: string; idAplikasi: string }): Promise<unknown>;
}
export interface JembatanIzinAplikasiNativeV1 {
  bacaInventaris(): Promise<unknown>;
  atur(input: { idAplikasi: string; izin: string; diizinkan: boolean }): Promise<unknown>;
}
export interface JembatanPerangkatLunakNativeV1 { bacaInventaris(): Promise<unknown>; bacaLayanan(): Promise<unknown>; }
export interface JembatanPerangkatNativeV1 { bacaInventaris(): Promise<unknown>; }
export interface JembatanJaringanNativeV1 {
  bacaStatus(): Promise<unknown>;
  atur(kunci: 'wifi' | 'bluetooth', aktif: boolean): Promise<unknown>;
}
/** Fase 518 — host wajib memeriksa ulang snapshot dependensi di dalam transaksi commit. */
export interface JembatanNASNativeV1 {
  pratinjauPemasangan(): Promise<unknown>;
  periksaDependensi(input: { idPratinjau: string }): Promise<unknown>;
  pasangDenganValidasiDependensi(input: {
    idPratinjau: string;
    izinDisetujui: string[];
    dependensiDiharapkan: Array<{
      id: string;
      versiDiminta: string;
      versiTerpasang: string | null;
      status: 'terpenuhi';
    }>;
  }): Promise<unknown>;
  hapus(input: { idAplikasi: string; konfirmasiId: string }): Promise<unknown>;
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
  readonly pengelolaAplikasi?: JembatanPengelolaAplikasiNativeV1;
  readonly pengelolaBerkas?: JembatanPengelolaBerkasNativeV1;
  readonly nas?: JembatanNASNativeV1;
  readonly status?: () => Promise<unknown>;
}
declare global { interface Window { nusantaraNative?: KontrakHostNativeV1; } }
