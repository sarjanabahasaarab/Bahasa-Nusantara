/** Fase 510 — pembacaan dan perubahan izin aplikasi melalui host native tepercaya. */
export const IZIN_APLIKASI = [
  'berkas-baca', 'berkas-tulis', 'kamera', 'mikrofon', 'lokasi',
  'jaringan', 'notifikasi', 'kontak', 'kalender', 'bluetooth',
] as const;
export type IzinAplikasi = typeof IZIN_APLIKASI[number];
export interface EntriIzinAplikasi {
  idAplikasi: string;
  namaAplikasi: string;
  izin: IzinAplikasi;
  diizinkan: boolean;
}
export interface HasilInventarisIzin {
  tersedia: boolean;
  entri: EntriIzinAplikasi[];
  pesan: string;
}
const ID = /^[a-z0-9][a-z0-9._-]{0,119}$/i;
function hostIzin() {
  if (typeof window === 'undefined') return undefined;
  const host = window.nusantaraNative;
  if (host?.versiApi !== 1 || !host.izinAplikasi ||
      typeof host.izinAplikasi.bacaInventaris !== 'function' ||
      typeof host.izinAplikasi.atur !== 'function') return undefined;
  return host.izinAplikasi;
}
export function normalisasiInventarisIzinAplikasi(raw: unknown): EntriIzinAplikasi[] | null {
  if (!Array.isArray(raw) || raw.length > 5000) return null;
  const hasil: EntriIzinAplikasi[] = [];
  const unik = new Set<string>();
  for (const item of raw) {
    if (!item || typeof item !== 'object' || Array.isArray(item)) return null;
    const data = item as Record<string, unknown>;
    if (typeof data.idAplikasi !== 'string' || !ID.test(data.idAplikasi) ||
        typeof data.namaAplikasi !== 'string' || !data.namaAplikasi.trim() || data.namaAplikasi.length > 120 ||
        typeof data.izin !== 'string' || !(IZIN_APLIKASI as readonly string[]).includes(data.izin) ||
        typeof data.diizinkan !== 'boolean') return null;
    const kunci = data.idAplikasi + ':' + data.izin;
    if (unik.has(kunci)) return null;
    unik.add(kunci);
    hasil.push({ idAplikasi: data.idAplikasi, namaAplikasi: data.namaAplikasi, izin: data.izin as IzinAplikasi, diizinkan: data.diizinkan });
  }
  return hasil;
}
export async function bacaIzinAplikasi(): Promise<HasilInventarisIzin> {
  const host = hostIzin();
  if (!host) return { tersedia: false, entri: [], pesan: 'Host native belum menyediakan inventaris izin aplikasi. Tidak ada izin yang diasumsikan aktif.' };
  try {
    const raw = await host.bacaInventaris();
    const entri = normalisasiInventarisIzinAplikasi(raw);
    return entri === null
      ? { tersedia: false, entri: [], pesan: 'Respons inventaris izin tidak valid. Data tidak ditampilkan.' }
      : { tersedia: true, entri, pesan: 'Status izin dibaca dari host native.' };
  } catch {
    return { tersedia: false, entri: [], pesan: 'Gagal membaca izin dari host. Status izin tidak dapat dipastikan.' };
  }
}
export async function aturIzinAplikasi(idAplikasi: string, izin: string, diizinkan: boolean): Promise<{ berhasil: boolean; pesan: string }> {
  const host = hostIzin();
  if (!host) return { berhasil: false, pesan: 'Pengelolaan izin native belum tersedia.' };
  if (!ID.test(idAplikasi) || !(IZIN_APLIKASI as readonly string[]).includes(izin) || typeof diizinkan !== 'boolean') {
    return { berhasil: false, pesan: 'Permintaan perubahan izin tidak valid.' };
  }
  try {
    const raw = await host.atur({ idAplikasi, izin, diizinkan });
    if (!raw || typeof raw !== 'object' || Array.isArray(raw) ||
        (raw as Record<string, unknown>).berhasil !== true) {
      return { berhasil: false, pesan: raw && typeof raw === 'object' && typeof (raw as Record<string, unknown>).pesan === 'string'
        ? String((raw as Record<string, unknown>).pesan).slice(0, 240)
        : 'Host tidak mengonfirmasi perubahan izin.' };
    }
    return { berhasil: true, pesan: typeof (raw as Record<string, unknown>).pesan === 'string'
      ? String((raw as Record<string, unknown>).pesan).slice(0, 240) : 'Host mengonfirmasi perubahan izin.' };
  } catch {
    return { berhasil: false, pesan: 'Perubahan izin gagal. Status harus dibaca ulang dari host.' };
  }
}
