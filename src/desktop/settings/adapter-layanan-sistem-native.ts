/**
 * Adapter renderer untuk layanan sistem native NUSANTARA OS v1.
 * Adapter hanya memvalidasi kontrak dan envelope respons. Otorisasi,
 * audit, validasi perangkat, dan readback tetap tanggung jawab host tepercaya.
 */
import type { KontrakHostNativeV1 } from './kontrak-host-native';
import {
  hasilLayananValid,
  type HasilLayanan,
  type KapabilitasLayanan,
  type KonteksPermintaanNative,
  type LayananSistemNusantaraV1,
  type PermintaanMutasiNative,
} from './kontrak-layanan-sistem-nusantara-v1';

type Objek = Record<string, unknown>;
function objek(nilai: unknown): nilai is Objek {
  return !!nilai && typeof nilai === 'object' && !Array.isArray(nilai);
}
function fungsi(nilai: unknown, nama: string): boolean {
  return objek(nilai) && typeof nilai[nama] === 'function';
}
function kapabilitasValid(nilai: unknown): nilai is KapabilitasLayanan {
  if (!objek(nilai) || typeof nilai.tersedia !== 'boolean' || nilai.versiKontrak !== 1 || !Array.isArray(nilai.operasi)) return false;
  if (!nilai.operasi.every(op => typeof op === 'string' && op.length > 0 && op.length <= 80)) return false;
  return nilai.alasan === undefined || (typeof nilai.alasan === 'string' && nilai.alasan.length <= 240);
}
function idPermintaan(ctx: KonteksPermintaanNative | PermintaanMutasiNative): string {
  return typeof ctx?.idPermintaan === 'string' && ctx.idPermintaan.length > 0 && ctx.idPermintaan.length <= 128
    ? ctx.idPermintaan : 'permintaan-tidak-valid';
}
function gagal<T>(id: string, pesan: string): HasilLayanan<T> {
  return { berhasil: false, kode: 'GAGAL', pesan, idPermintaan: id };
}
async function amanHasil<T>(operasi: () => Promise<unknown>, id: string): Promise<HasilLayanan<T>> {
  try {
    const respons = await operasi();
    return hasilLayananValid<T>(respons) ? respons : gagal<T>(id, 'Respons layanan sistem tidak sesuai kontrak.');
  } catch {
    return gagal<T>(id, 'Layanan sistem gagal merespons.');
  }
}
async function amanKapabilitas(operasi: () => Promise<unknown>): Promise<KapabilitasLayanan> {
  try {
    const respons = await operasi();
    return kapabilitasValid(respons) ? respons : { tersedia: false, versiKontrak: 1, operasi: [], alasan: 'Respons kapabilitas tidak valid.' };
  } catch {
    return { tersedia: false, versiKontrak: 1, operasi: [], alasan: 'Layanan kapabilitas gagal dibaca.' };
  }
}

export interface AdapterLayananSistemNativeV1 {
  readonly versiKontrak: 1;
  readonly layanan: LayananSistemNusantaraV1;
}

function layananValid(api: unknown): api is LayananSistemNusantaraV1 {
  if (!objek(api) || api.versiKontrak !== 1) return false;
  if (api.jaringan !== undefined && (!fungsi(api.jaringan, 'kapabilitas') || !fungsi(api.jaringan, 'daftarPerangkat') || !fungsi(api.jaringan, 'bacaKonfigurasi') || !fungsi(api.jaringan, 'aturRadio') || !fungsi(api.jaringan, 'aturKonfigurasi'))) return false;
  if (api.perangkat !== undefined && (!fungsi(api.perangkat, 'kapabilitas') || !fungsi(api.perangkat, 'inventaris'))) return false;
  if (api.keamanan !== undefined && (!fungsi(api.keamanan, 'kapabilitas') || !fungsi(api.keamanan, 'bacaStatus') || !fungsi(api.keamanan, 'mintaAudit'))) return false;
  if (api.paket !== undefined && (!fungsi(api.paket, 'kapabilitas') || !fungsi(api.paket, 'daftar'))) return false;
  if (api.daya !== undefined && (!fungsi(api.daya, 'kapabilitas') || !fungsi(api.daya, 'baca'))) return false;
  return true;
}

/** Tidak membuat backend palsu: undefined berarti host belum menyediakan layanan v1. */
export function buatAdapterLayananSistemNativeV1(host?: unknown): AdapterLayananSistemNativeV1 | undefined {
  const kandidat = host ?? (typeof window !== 'undefined' ? window.nusantaraNative : undefined);
  if (!objek(kandidat) || kandidat.versiApi !== 1 || !layananValid(kandidat.layananSistem)) return undefined;
  const api = kandidat.layananSistem;
  const layanan: LayananSistemNusantaraV1 = { versiKontrak: 1 };

  if (api.jaringan) {
    const s = api.jaringan;
    layanan.jaringan = {
      kapabilitas: () => amanKapabilitas(() => s.kapabilitas()),
      daftarPerangkat: ctx => amanHasil(() => s.daftarPerangkat(ctx), idPermintaan(ctx)),
      bacaKonfigurasi: (id, ctx) => amanHasil(() => s.bacaKonfigurasi(id, ctx), idPermintaan(ctx)),
      aturRadio: (id, aktif, req) => amanHasil(() => s.aturRadio(id, aktif, req), idPermintaan(req)),
      aturKonfigurasi: (id, konfigurasi, req) => amanHasil(() => s.aturKonfigurasi(id, konfigurasi, req), idPermintaan(req)),
    };
  }
  if (api.perangkat) {
    const s = api.perangkat;
    layanan.perangkat = {
      kapabilitas: () => amanKapabilitas(() => s.kapabilitas()),
      inventaris: ctx => amanHasil(() => s.inventaris(ctx), idPermintaan(ctx)),
    };
  }
  if (api.keamanan) {
    const s = api.keamanan;
    layanan.keamanan = {
      kapabilitas: () => amanKapabilitas(() => s.kapabilitas()),
      bacaStatus: ctx => amanHasil(() => s.bacaStatus(ctx), idPermintaan(ctx)),
      mintaAudit: (ruangLingkup, req) => amanHasil(() => s.mintaAudit(ruangLingkup, req), idPermintaan(req)),
    };
  }
  if (api.paket) {
    const s = api.paket;
    layanan.paket = {
      kapabilitas: () => amanKapabilitas(() => s.kapabilitas()),
      daftar: ctx => amanHasil(() => s.daftar(ctx), idPermintaan(ctx)),
    };
  }
  if (api.daya) {
    const s = api.daya;
    layanan.daya = {
      kapabilitas: () => amanKapabilitas(() => s.kapabilitas()),
      baca: ctx => amanHasil(() => s.baca(ctx), idPermintaan(ctx)),
    };
  }

  return Object.freeze({ versiKontrak: 1 as const, layanan: Object.freeze(layanan) });
}
