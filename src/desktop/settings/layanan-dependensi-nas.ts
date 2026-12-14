/**
 * Fase 516 — pemeriksaan dependensi NAS sebelum transaksi pemasangan.
 * Data resolusi berasal dari host native; UI tidak menebak versi atau repositori.
 */
export type StatusDependensiNAS = 'terpenuhi' | 'hilang' | 'tidak-kompatibel' | 'konflik';
export interface ItemDependensiNAS {
  id: string;
  versiDiminta: string;
  versiTerpasang: string | null;
  status: StatusDependensiNAS;
}
export interface HasilPemeriksaanDependensiNAS {
  berhasil: boolean;
  dapatDipasang: boolean;
  pesan: string;
  daftar: ItemDependensiNAS[];
  konflik: string[];
  siklus: string[];
}
const ID = /^[a-z0-9][a-z0-9._-]{0,119}$/i;
const VERSI = /^[0-9A-Za-z*^~<>=|.+ -]{1,80}$/;
const BATAS_ITEM = 128;
function gagal(pesan: string): HasilPemeriksaanDependensiNAS {
  return { berhasil: false, dapatDipasang: false, pesan, daftar: [], konflik: [], siklus: [] };
}
/** Host wajib mengulang resolusi secara atomik ketika transaksi commit. */
export async function periksaDependensiPaketNASDesktop(idPratinjau: string): Promise<HasilPemeriksaanDependensiNAS> {
  if (!/^[a-zA-Z0-9_-]{16,160}$/.test(idPratinjau)) return gagal('Token pratinjau tidak valid; pemeriksaan dependensi ditolak.');
  if (typeof window === 'undefined') return gagal('Host native tidak tersedia; dependensi tidak dapat diverifikasi.');
  const host = window.nusantaraNative as (typeof window.nusantaraNative & {
    nas?: { periksaDependensi?: (input: { idPratinjau: string }) => Promise<unknown> };
  }) | undefined;
  if (host?.versiApi !== 1 || typeof host.nas?.periksaDependensi !== 'function') {
    return gagal('Host belum menyediakan pemeriksa dependensi NAS API v1. Pemasangan tetap dikunci.');
  }
  let raw: unknown;
  try {
    raw = await Promise.race([
      host.nas.periksaDependensi({ idPratinjau }),
      new Promise<never>((_, reject) => setTimeout(() => reject(new Error('timeout')), 5000)),
    ]);
  } catch {
    return gagal('Pemeriksaan dependensi gagal atau melewati batas waktu.');
  }
  if (!raw || typeof raw !== 'object' || Array.isArray(raw)) return gagal('Respons pemeriksaan dependensi tidak valid.');
  const data = raw as Record<string, unknown>;
  if (typeof data.berhasil !== 'boolean' || !Array.isArray(data.daftar) ||
      data.daftar.length > BATAS_ITEM || !Array.isArray(data.konflik) ||
      data.konflik.length > BATAS_ITEM || !Array.isArray(data.siklus) ||
      data.siklus.length > BATAS_ITEM ||
      !data.konflik.every(x => typeof x === 'string' && x.length > 0 && x.length <= 240) ||
      !data.siklus.every(x => typeof x === 'string' && x.length > 0 && x.length <= 240) ||
      typeof data.pesan !== 'string' || data.pesan.length > 300) {
    return gagal('Metadata dependensi tidak memenuhi kontrak keamanan.');
  }
  const daftar: ItemDependensiNAS[] = [];
  const ids = new Set<string>();
  for (const rawItem of data.daftar) {
    if (!rawItem || typeof rawItem !== 'object' || Array.isArray(rawItem)) return gagal('Item dependensi tidak valid.');
    const item = rawItem as Record<string, unknown>;
    if (typeof item.id !== 'string' || !ID.test(item.id) || ids.has(item.id) ||
        typeof item.versiDiminta !== 'string' || !VERSI.test(item.versiDiminta) ||
        !(item.versiTerpasang === null || (typeof item.versiTerpasang === 'string' && VERSI.test(item.versiTerpasang))) ||
        !['terpenuhi','hilang','tidak-kompatibel','konflik'].includes(String(item.status))) {
      return gagal('Identitas atau rentang versi dependensi tidak valid.');
    }
    ids.add(item.id);
    daftar.push({ id:item.id, versiDiminta:item.versiDiminta, versiTerpasang:item.versiTerpasang as string | null, status:item.status as StatusDependensiNAS });
  }
  const konflik = data.konflik as string[];
  const siklus = data.siklus as string[];
  const semuaTerpenuhi = daftar.every(item => item.status === 'terpenuhi');
  const dapatDipasang = data.berhasil === true && semuaTerpenuhi && konflik.length === 0 && siklus.length === 0;
  return {
    berhasil: true, dapatDipasang,
    pesan: dapatDipasang ? 'Semua dependensi terpenuhi; tidak ditemukan konflik atau siklus versi.'
      : 'Pemasangan dikunci: ada dependensi hilang/tidak cocok, konflik versi, siklus, atau hasil resolusi gagal.',
    daftar, konflik: [...konflik], siklus: [...siklus],
  };
}

/**
 * Membandingkan snapshot preflight awal dengan hasil pemeriksaan terbaru.
 * Urutan daftar dari host tidak memengaruhi hasil; perubahan versi/status selalu terdeteksi.
 */
export function dependensiMasihSama(
  awal: HasilPemeriksaanDependensiNAS,
  terbaru: HasilPemeriksaanDependensiNAS,
): boolean {
  if (!awal.dapatDipasang || !terbaru.dapatDipasang ||
      awal.daftar.length !== terbaru.daftar.length) return false;
  const normalisasi = (hasil: HasilPemeriksaanDependensiNAS) => hasil.daftar
    .map(item => ({
      id: item.id,
      versiDiminta: item.versiDiminta,
      versiTerpasang: item.versiTerpasang,
      status: item.status,
    }))
    .sort((a,b) => a.id.localeCompare(b.id));
  return JSON.stringify(normalisasi(awal)) === JSON.stringify(normalisasi(terbaru)) &&
    awal.konflik.length === terbaru.konflik.length &&
    terbaru.konflik.length === 0 &&
    awal.siklus.length === terbaru.siklus.length &&
    terbaru.siklus.length === 0;
}
