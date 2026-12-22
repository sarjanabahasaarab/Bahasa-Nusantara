/**
 * Kontrak layanan sistem native NUSANTARA OS v1.
 * Netral terhadap host: tidak mengikat UI pada Linux, DBus, systemd,
 * NetworkManager, shell, atau API sistem operasi lain.
 * Otorisasi, audit, validasi, dan readback mutasi wajib dilakukan host.
 */
export type KodeHasilLayanan = 'TIDAK_DIDUKUNG' | 'TIDAK_DIOTORISASI' | 'INPUT_TIDAK_VALID' | 'KONFLIK_KEADAAN' | 'SUMBER_DAYA_TIDAK_ADA' | 'GAGAL';
export type HasilLayanan<T> =
  | { berhasil: true; data: T; idPermintaan: string }
  | { berhasil: false; kode: KodeHasilLayanan; pesan: string; idPermintaan: string };
export interface KapabilitasLayanan { tersedia: boolean; versiKontrak: 1; operasi: readonly string[]; alasan?: string; }
export interface KonteksPermintaanNative { idPermintaan: string; idSesi: string; }
export interface PermintaanMutasiNative extends KonteksPermintaanNative { alasan: string; }

export interface StatusPerangkatJaringan {
  id: string; jenis: 'wifi' | 'bluetooth' | 'ethernet' | 'lainnya';
  tersedia: boolean; aktif: boolean; terhubung: boolean; nama?: string;
}
export interface KonfigurasiJaringan { alamatIpv4?: string; gatewayIpv4?: string; dns?: readonly string[]; modeAlamat: 'otomatis' | 'manual'; }
export interface LayananJaringanNusantaraV1 {
  kapabilitas(): Promise<KapabilitasLayanan>;
  daftarPerangkat(ctx: KonteksPermintaanNative): Promise<HasilLayanan<readonly StatusPerangkatJaringan[]>>;
  bacaKonfigurasi(idPerangkat: string, ctx: KonteksPermintaanNative): Promise<HasilLayanan<KonfigurasiJaringan>>;
  aturRadio(idPerangkat: string, aktif: boolean, req: PermintaanMutasiNative): Promise<HasilLayanan<StatusPerangkatJaringan>>;
  aturKonfigurasi(idPerangkat: string, konfigurasi: KonfigurasiJaringan, req: PermintaanMutasiNative): Promise<HasilLayanan<KonfigurasiJaringan>>;
}
export interface PerangkatSistem { id: string; kelas: string; nama: string; vendor?: string; status: 'siap' | 'nonaktif' | 'galat' | 'tidak_dikenal'; driver: { tersedia: boolean; versi?: string; sumber?: string }; }
export interface LayananPerangkatNusantaraV1 {
  kapabilitas(): Promise<KapabilitasLayanan>;
  inventaris(ctx: KonteksPermintaanNative): Promise<HasilLayanan<readonly PerangkatSistem[]>>;
}
export interface StatusPerlindunganSistem { proteksiAktif: boolean; firewallAktif: boolean; isolasiAplikasiAktif: boolean; pemeriksaanTerakhir?: string; temuanBelumDitangani: number; }
export interface LayananKeamananNusantaraV1 {
  kapabilitas(): Promise<KapabilitasLayanan>;
  bacaStatus(ctx: KonteksPermintaanNative): Promise<HasilLayanan<StatusPerlindunganSistem>>;
  mintaAudit(ruangLingkup: readonly string[], req: PermintaanMutasiNative): Promise<HasilLayanan<{ idAudit: string; status: 'diterima' }>>;
}
export interface PaketTerpasangNusantara { id: string; nama: string; versi: string; sumber: 'resmi' | 'tepercaya' | 'lokal' | 'kompatibilitas'; ukuranTerpasang: number; ditandatangani: boolean; }
export interface LayananPaketNusantaraV1 { kapabilitas(): Promise<KapabilitasLayanan>; daftar(ctx: KonteksPermintaanNative): Promise<HasilLayanan<readonly PaketTerpasangNusantara[]>>; }
export interface StatusDayaSistem { sumberDaya: 'listrik' | 'baterai' | 'tidak_diketahui'; persentaseBaterai?: number; sedangMengisi?: boolean; mode: 'hemat' | 'seimbang' | 'performa'; }
export interface LayananDayaNusantaraV1 { kapabilitas(): Promise<KapabilitasLayanan>; baca(ctx: KonteksPermintaanNative): Promise<HasilLayanan<StatusDayaSistem>>; }
export interface LayananSistemNusantaraV1 {
  versiKontrak: 1; jaringan?: LayananJaringanNusantaraV1; perangkat?: LayananPerangkatNusantaraV1;
  keamanan?: LayananKeamananNusantaraV1; paket?: LayananPaketNusantaraV1; daya?: LayananDayaNusantaraV1;
}
/** Validasi envelope respons; bukan pengganti validasi/otorisasi di host. */
export function hasilLayananValid<T>(nilai: unknown): nilai is HasilLayanan<T> {
  if (!nilai || typeof nilai !== 'object' || Array.isArray(nilai)) return false;
  const r = nilai as Record<string, unknown>;
  if (typeof r.idPermintaan !== 'string' || r.idPermintaan.length === 0 || r.idPermintaan.length > 128) return false;
  if (r.berhasil === true) return Object.prototype.hasOwnProperty.call(r, 'data');
  if (r.berhasil !== false || typeof r.pesan !== 'string' || r.pesan.length > 500) return false;
  return ['TIDAK_DIDUKUNG','TIDAK_DIOTORISASI','INPUT_TIDAK_VALID','KONFLIK_KEADAAN','SUMBER_DAYA_TIDAK_ADA','GAGAL'].includes(String(r.kode));
}
