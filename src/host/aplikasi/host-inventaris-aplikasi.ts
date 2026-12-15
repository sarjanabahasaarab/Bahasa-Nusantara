/**
 * Fase 379 — jembatan inventaris aplikasi untuk executable host.
 *
 * Executable desktop menggabungkan hasil fungsi ini ke objek API v1 yang
 * diekspos sebagai window.nusantaraNative. Renderer tidak dapat memilih
 * program, argumen, platform, atau jalur filesystem.
 */
import {
  bacaInventarisAplikasiHost,
  type HasilInventarisNative,
  type OpsiJalankanInventaris,
} from './inventaris-aplikasi-native';

export interface LayananInventarisAplikasiHost {
  listar(): Promise<HasilInventarisNative>;
}
export interface OpsiHostInventarisAplikasi extends OpsiJalankanInventaris {
  baca?: () => Promise<HasilInventarisNative>;
}

/** Membuat API aplikasi.listar() yang aman untuk digabungkan ke Host API v1. */
export function buatHostInventarisAplikasi(
  opsi: OpsiHostInventarisAplikasi = {},
): { versiApi: 1; aplikasi: LayananInventarisAplikasiHost } {
  const baca = opsi.baca ?? (() => bacaInventarisAplikasiHost(opsi));
  return {
    versiApi: 1,
    aplikasi: {
      async listar(): Promise<HasilInventarisNative> {
        try {
          const hasil = await baca();
          if (!hasil || typeof hasil !== 'object' || typeof hasil.berhasil !== 'boolean' ||
              !Array.isArray(hasil.aplikasi) || hasil.aplikasi.length > 2000) {
            return { berhasil: false, aplikasi: [], pesan: 'Respons inventaris host tidak valid.' };
          }
          if (!hasil.berhasil) return {
            berhasil: false, aplikasi: [],
            pesan: typeof hasil.pesan === 'string' ? hasil.pesan.slice(0, 240) : 'Inventaris aplikasi tidak tersedia.',
          };
          const id = new Set<string>();
          for (const item of hasil.aplikasi) {
            if (!item || typeof item.id !== 'string' || !/^[a-z0-9][a-z0-9._-]{0,119}$/i.test(item.id) ||
                id.has(item.id) || typeof item.nama !== 'string' || !item.nama.trim() || item.nama.length > 120 ||
                typeof item.versi !== 'string' || item.versi.length > 80 ||
                !(item.ukuranByte === null || (Number.isSafeInteger(item.ukuranByte) && item.ukuranByte >= 0)) ||
                typeof item.sumber !== 'string' || item.sumber.length > 160 ||
                !['sehat', 'perlu-perhatian', 'tidak-diketahui'].includes(item.status) ||
                !Array.isArray(item.izin) || item.izin.length > 128 ||
                !item.izin.every(izin => typeof izin === 'string' && izin.length <= 100)) {
              return { berhasil: false, aplikasi: [], pesan: 'Inventaris ditolak karena metadata tidak sesuai kontrak.' };
            }
            id.add(item.id);
          }
          return { berhasil: true, aplikasi: hasil.aplikasi };
        } catch {
          return { berhasil: false, aplikasi: [], pesan: 'Layanan inventaris aplikasi host gagal.' };
        }
      },
    },
  };
}
