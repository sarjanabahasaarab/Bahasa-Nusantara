/**
 * Fase 338 — kontrak inventaris aplikasi untuk Pusat Pengaturan.
 * Kontrak ini hanya membaca metadata. Operasi install/uninstall tetap terkunci
 * sampai host menyediakan API khusus dengan verifikasi paket, otorisasi, dan audit.
 */
export interface AplikasiTerpasangDesktop {
  id: string; nama: string; versi: string; ukuranByte: number | null; sumber: string;
  status: 'sehat' | 'perlu-perhatian' | 'tidak-diketahui'; izin: string[];
}
export interface HasilInventarisAplikasi { berhasil: boolean; aplikasi: AplikasiTerpasangDesktop[]; pesan?: string; }
export interface JembatanAplikasiNative { listar(): Promise<unknown>; }

const ID_VALID = /^[a-z0-9][a-z0-9._-]{0,119}$/i;
export const BATAS_WAKTU_INVENTARIS_APLIKASI_MS = 15_000;

function normalisasiAplikasi(value: unknown): AplikasiTerpasangDesktop | undefined {
  if (!value || typeof value !== 'object' || Array.isArray(value)) return undefined;
  const item = value as Record<string, unknown>;
  if (typeof item.id !== 'string' || !ID_VALID.test(item.id) ||
      typeof item.nama !== 'string' || !item.nama.trim() || item.nama.length > 120 ||
      typeof item.versi !== 'string' || item.versi.length > 80 ||
      !(item.ukuranByte === null || (Number.isSafeInteger(item.ukuranByte) && (item.ukuranByte as number) >= 0)) ||
      typeof item.sumber !== 'string' || item.sumber.length > 160 ||
      !['sehat', 'perlu-perhatian', 'tidak-diketahui'].includes(String(item.status)) ||
      !Array.isArray(item.izin) || item.izin.length > 128 ||
      !item.izin.every(izin => typeof izin === 'string' && izin.length <= 100)) return undefined;
  return { id: item.id, nama: item.nama, versi: item.versi, ukuranByte: item.ukuranByte as number | null,
    sumber: item.sumber, status: item.status as AplikasiTerpasangDesktop['status'], izin: [...item.izin] as string[] };
}

/** Membaca inventaris dengan batas waktu; fungsi tidak mengubah instalasi sistem. */
export async function bacaInventarisAplikasiNative(
  batasWaktuMs = BATAS_WAKTU_INVENTARIS_APLIKASI_MS,
): Promise<HasilInventarisAplikasi> {
  if (!Number.isFinite(batasWaktuMs) || batasWaktuMs < 1 || batasWaktuMs > 60_000) {
    return { berhasil: false, aplikasi: [], pesan: 'Batas waktu inventaris tidak valid.' };
  }
  if (typeof window === 'undefined') return { berhasil: false, aplikasi: [], pesan: 'Inventaris hanya tersedia pada host NUSANTARA.' };
  const host = (window as unknown as { nusantaraNative?: { versiApi: number; aplikasi?: JembatanAplikasiNative } }).nusantaraNative;
  if (!host || host.versiApi !== 1 || !host.aplikasi || typeof host.aplikasi.listar !== 'function') {
    return { berhasil: false, aplikasi: [], pesan: 'Host belum menyediakan layanan inventaris aplikasi. Daftar aplikasi belum dapat dibaca dari sistem.' };
  }
  let pengaturWaktu: ReturnType<typeof setTimeout> | undefined;
  try {
    const response = await Promise.race([
      host.aplikasi.listar(),
      new Promise<never>((_, reject) => {
        pengaturWaktu = setTimeout(() => reject(new Error('batas-waktu')), batasWaktuMs);
      }),
    ]);
    if (!response || typeof response !== 'object' || Array.isArray(response)) {
      return { berhasil: false, aplikasi: [], pesan: 'Respons inventaris dari host tidak valid.' };
    }
    const data = response as Record<string, unknown>;
    if (data.berhasil !== true || !Array.isArray(data.aplikasi) || data.aplikasi.length > 2000) {
      return { berhasil: false, aplikasi: [], pesan: typeof data.pesan === 'string' ? data.pesan.slice(0, 240) : 'Host gagal membaca inventaris aplikasi.' };
    }
    const aplikasi = data.aplikasi.map(normalisasiAplikasi);
    if (aplikasi.some(item => !item)) return { berhasil: false, aplikasi: [], pesan: 'Inventaris ditolak karena metadata aplikasi tidak sesuai kontrak.' };
    const ids = aplikasi.map(item => item!.id);
    if (new Set(ids).size !== ids.length) return { berhasil: false, aplikasi: [], pesan: 'Inventaris ditolak karena terdapat ID aplikasi duplikat.' };
    return { berhasil: true, aplikasi: aplikasi as AplikasiTerpasangDesktop[] };
  } catch (error) {
    if (error instanceof Error && error.message === 'batas-waktu') {
      return { berhasil: false, aplikasi: [], pesan: 'Host terlalu lama merespons inventaris aplikasi. Coba muat ulang.' };
    }
    return { berhasil: false, aplikasi: [], pesan: 'Layanan host gagal dihubungi. Tidak ada perubahan sistem yang dilakukan.' };
  } finally {
    if (pengaturWaktu !== undefined) clearTimeout(pengaturWaktu);
  }
}
