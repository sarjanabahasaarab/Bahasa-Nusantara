/**
 * Fase 385 — router RPC Host API v1 untuk WebView.
 *
 * Hanya metode eksplisit yang diterbitkan. Renderer tidak pernah memilih
 * nama properti bebas, channel IPC, perintah shell, atau objek host internal.
 */
import type { HostAPIv1 } from './host-api-v1';

export interface PermintaanHostAPIV1 {
  tipe: 'host:permintaan';
  id: string;
  layanan: string;
  metode: string;
  argumen?: unknown[];
}

export interface ResponsHostAPIV1 {
  tipe: 'host:respons';
  id: string;
  berhasil: boolean;
  data?: unknown;
  galat?: string;
}

interface LayananKeamananPerangkatTerbatas {
  daftar?: () => Promise<unknown>;
  cabutPerangkat?: (idPerangkat: string) => Promise<unknown>;
  cabutPerangkatLain?: () => Promise<unknown>;
}

interface LayananPengaturanTerbatas {
  bacaKapabilitas?: () => Promise<unknown>;
  baca?: (kunci: string) => Promise<unknown>;
  terapkan?: (kunci: string, nilai: boolean | number | string) => Promise<unknown>;
}

function idValid(id: unknown): id is string {
  return typeof id === 'string' && /^[A-Za-z0-9_-]{1,64}$/.test(id);
}

function kunciValid(kunci: unknown): kunci is string {
  return typeof kunci === 'string' && /^[A-Za-z0-9._:-]{1,120}$/.test(kunci);
}

function tokenPerangkatValid(value: unknown): value is string {
  return typeof value === 'string' && /^[A-Za-z0-9._-]{1,128}$/.test(value);
}

function nilaiValid(nilai: unknown): nilai is boolean | number | string {
  return typeof nilai === 'boolean' ||
    (typeof nilai === 'number' && Number.isFinite(nilai)) ||
    (typeof nilai === 'string' && nilai.length <= 4096);
}

export function statusHostAPIV1(api?: HostAPIv1 | null): {
  tersedia: boolean;
  aplikasi: boolean;
  pengaturan: { bacaKapabilitas: boolean; baca: boolean; terapkan: boolean };
  keamanan: { daftarPerangkat: boolean; cabutPerangkat: boolean; cabutPerangkatLain: boolean };
} {
  const pengaturan = (api?.pengaturan || {}) as LayananPengaturanTerbatas;
  const keamanan = (api?.keamanan || {}) as LayananKeamananPerangkatTerbatas;
  return {
    tersedia: !!api && api.versiApi === 1,
    aplikasi: !!api && api.versiApi === 1 && typeof api.aplikasi?.listar === 'function',
    pengaturan: {
      bacaKapabilitas: typeof pengaturan.bacaKapabilitas === 'function',
      baca: typeof pengaturan.baca === 'function',
      terapkan: typeof pengaturan.terapkan === 'function',
    },
    keamanan: {
      daftarPerangkat: typeof keamanan.daftar === 'function',
      cabutPerangkat: typeof keamanan.cabutPerangkat === 'function',
      cabutPerangkatLain: typeof keamanan.cabutPerangkatLain === 'function',
    },
  };
}

export async function jalankanPermintaanHostAPIV1(
  api: HostAPIv1 | null | undefined,
  permintaan: unknown,
): Promise<ResponsHostAPIV1> {
  const calon = permintaan as Partial<PermintaanHostAPIV1> | null;
  const id = idValid(calon?.id) ? calon.id : 'permintaan-tidak-valid';
  const gagal = (galat: string): ResponsHostAPIV1 => ({ tipe: 'host:respons', id, berhasil: false, galat });

  if (!api || api.versiApi !== 1) return gagal('Host API v1 tidak tersedia.');
  if (!calon || calon.tipe !== 'host:permintaan' || !idValid(calon.id) ||
      !Array.isArray(calon.argumen ?? []) || (calon.argumen ?? []).length > 2) {
    return gagal('Format permintaan Host API tidak valid.');
  }
  const args = calon.argumen ?? [];

  try {
    if (calon.layanan === 'aplikasi' && calon.metode === 'listar' && args.length === 0) {
      return { tipe: 'host:respons', id, berhasil: true, data: await api.aplikasi.listar() };
    }

    if (calon.layanan === 'keamanan') {
      const keamanan = (api.keamanan || {}) as LayananKeamananPerangkatTerbatas;
      if (calon.metode === 'daftarPerangkat' && args.length === 0 && typeof keamanan.daftar === 'function') {
        return { tipe: 'host:respons', id, berhasil: true, data: await keamanan.daftar() };
      }
      if (calon.metode === 'cabutPerangkat' && args.length === 1 && tokenPerangkatValid(args[0]) &&
          typeof keamanan.cabutPerangkat === 'function') {
        return { tipo: 'host:respons', id, berhasil: true, data: await keamanan.cabutPerangkat(args[0]) };
      }
      if (calon.metode === 'cabutPerangkatLain' && args.length === 0 &&
          typeof keamanan.cabutPerangkatLain === 'function') {
        return { tipo: 'host:respons', id, berhasil: true, data: await keamanan.cabutPerangkatLain() };
      }
    }

    if (calon.layanan === 'pengaturan') {
      const pengaturan = (api.pengaturan || {}) as LayananPengaturanTerbatas;
      if (calon.metode === 'bacaKapabilitas' && args.length === 0 &&
          typeof pengaturan.bacaKapabilitas === 'function') {
        return { tipe: 'host:respons', id, berhasil: true, data: await pengaturan.bacaKapabilitas() };
      }
      if (calon.metode === 'baca' && args.length === 1 && kunciValid(args[0]) &&
          typeof pengaturan.baca === 'function') {
        return { tipe: 'host:respons', id, berhasil: true, data: await pengaturan.baca(args[0]) };
      }
      if (calon.metode === 'terapkan' && args.length === 2 && kunciValid(args[0]) &&
          nilaiValid(args[1]) && typeof pengaturan.terapkan === 'function') {
        return { tipe: 'host:respons', id, berhasil: true, data: await pengaturan.terapkan(args[0], args[1]) };
      }
    }
    return gagal('Layanan atau metode Host API tidak diizinkan atau tidak tersedia.');
  } catch {
    return gagal('Layanan host gagal memproses permintaan.');
  }
}
