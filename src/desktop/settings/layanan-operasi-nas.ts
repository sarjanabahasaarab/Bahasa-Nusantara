/**
 * Fase 339 — gerbang operasi paket NAS untuk UI desktop.
 * UI hanya memakai token pratinjau host; tidak pernah mengirim jalur filesystem.
 */
export interface PratinjauPaketNASDesktop {
  idPratinjau: string;
  idAplikasi: string;
  nama: string;
  versi: string;
  penerbit: string;
  ditandatangani: boolean;
  penerbitTepercaya: boolean;
  targetKompatibel: boolean;
  ukuranByte: number;
  izin: string[];
  dapatDipasang: boolean;
  alasan: string[];
}

export interface HasilOperasiNASDesktop {
  berhasil: boolean;
  pesan: string;
  idAplikasi?: string;
  nama?: string;
  versi?: string;
}

export interface LayananOperasiNASDesktop {
  pratinjauPemasangan(): Promise<unknown>;
  pasang(input: { idPratinjau: string; izinDisetujui: string[] }): Promise<unknown>;
  hapus(input: { idAplikasi: string; konfirmasiId: string }): Promise<unknown>;
}

declare global {
  interface Window {
    nusantaraNative?: {
      versiApi: number;
      nas?: LayananOperasiNASDesktop;
    } & Record<string, unknown>;
  }
}

const ID_VALID = /^[a-z0-9][a-z0-9._-]{0,119}$/i;
const TOKEN_VALID = /^[a-zA-Z0-9_-]{16,160}$/;
const IZIN_VALID = new Set(['berkas-baca','berkas-tulis','jaringan','kamera','mikrofon','lokasi','notifikasi']);

function layanan(): LayananOperasiNASDesktop | undefined {
  if (typeof window === 'undefined') return undefined;
  const host = (window as unknown as { nusantaraNative?: { versiApi: number; nas?: LayananOperasiNASDesktop } }).nusantaraNative;
  if (host?.versiApi !== 1 || !host.nas ||
      typeof host.nas.pratinjauPemasangan !== 'function' ||
      typeof host.nas.pasang !== 'function' ||
      typeof host.nas.hapus !== 'function') return undefined;
  return host.nas;
}

function hasilOperasi(value: unknown): HasilOperasiNASDesktop {
  if (!value || typeof value !== 'object' || Array.isArray(value)) {
    return { berhasil: false, pesan: 'Respons host NAS tidak valid.' };
  }
  const data = value as Record<string, unknown>;
  return {
    berhasil: data.berhasil === true,
    pesan: typeof data.pesan === 'string' ? data.pesan.slice(0, 300) : 'Host tidak memberikan keterangan operasi.',
    ...(typeof data.idAplikasi === 'string' ? { idAplikasi: data.idAplikasi } : {}),
    ...(typeof data.nama === 'string' ? { nama: data.nama } : {}),
    ...(typeof data.versi === 'string' ? { versi: data.versi } : {}),
  };
}

export async function pratinjauPaketNASDesktop(): Promise<{ tersedia: boolean; pratinjau?: PratinjauPaketNASDesktop; pesan: string }> {
  const host = layanan();
  if (!host) return { tersedia: false, pesan: 'Host belum menyediakan mesin pemasangan NAS API v1.' };
  try {
    const value = await host.pratinjauPemasangan();
    if (!value || typeof value !== 'object' || Array.isArray(value)) return { tersedia: true, pesan: 'Pratinjau paket dari host tidak valid.' };
    const p = value as Record<string, unknown>;
    const izinValid = Array.isArray(p.izin) && p.izin.length <= 128 &&
      p.izin.every(x => typeof x === 'string' && IZIN_VALID.has(x));
    if (typeof p.idPratinjau !== 'string' || !TOKEN_VALID.test(p.idPratinjau) ||
        typeof p.idAplikasi !== 'string' || !ID_VALID.test(p.idAplikasi) ||
        typeof p.nama !== 'string' || !p.nama.trim() || p.nama.length > 120 ||
        typeof p.versi !== 'string' || p.versi.length > 80 ||
        typeof p.penerbit !== 'string' || p.penerbit.length > 160 ||
        typeof p.ditandatangani !== 'boolean' || typeof p.penerbitTepercaya !== 'boolean' ||
        typeof p.targetKompatibel !== 'boolean' || !Number.isSafeInteger(p.ukuranByte) ||
        (p.ukuranByte as number) < 0 || !izinValid || typeof p.dapatDipasang !== 'boolean' ||
        !Array.isArray(p.alasan) || p.alasan.length > 32 ||
        !p.alasan.every(x => typeof x === 'string' && x.length <= 240)) {
      return { tersedia: true, pesan: 'Pratinjau ditolak: metadata paket tidak memenuhi kontrak keamanan.' };
    }
    const pratinjau: PratinjauPaketNASDesktop = {
      idPratinjau:p.idPratinjau,idAplikasi:p.idAplikasi,nama:p.nama,versi:p.versi,penerbit:p.penerbit,
      ditandatangani:p.ditandatangani,penerbitTepercaya:p.penerbitTepercaya,
      targetKompatibel:p.targetKompatibel,ukuranByte:p.ukuranByte as number,
      izin:p.izin as string[],dapatDipasang:p.dapatDipasang,alasan:p.alasan as string[],
    };
    if (!pratinjau.ditandatangani || !pratinjau.penerbitTepercaya || !pratinjau.targetKompatibel) {
      pratinjau.dapatDipasang = false;
    }
    return { tersedia: true, pratinjau, pesan: pratinjau.dapatDipasang ? 'Paket lolos pratinjau host.' : 'Paket belum memenuhi kebijakan pemasangan aman.' };
  } catch {
    return { tersedia: true, pesan: 'Host gagal memeriksa paket NAS. Tidak ada perubahan sistem.' };
  }
}

export async function pasangPaketNASDesktop(idPratinjau: string, izinDisetujui: string[]): Promise<HasilOperasiNASDesktop> {
  const host = layanan();
  if (!host) return { berhasil:false,pesan:'Mesin pemasangan NAS belum tersedia pada host.' };
  if (!TOKEN_VALID.test(idPratinjau) || !Array.isArray(izinDisetujui) ||
      izinDisetujui.length > 128 || !izinDisetujui.every(x => IZIN_VALID.has(x)) ||
      new Set(izinDisetujui).size !== izinDisetujui.length) {
    return { berhasil:false,pesan:'Persetujuan pemasangan tidak valid.' };
  }
  try { return hasilOperasi(await host.pasang({ idPratinjau, izinDisetujui:[...izinDisetujui] })); }
  catch { return { berhasil:false,pesan:'Pemasangan gagal di host. Periksa jurnal transaksi dan status pemulihan.' }; }
}

export async function hapusPaketNASDesktop(idAplikasi: string, konfirmasiId: string): Promise<HasilOperasiNASDesktop> {
  const host = layanan();
  if (!host) return { berhasil:false,pesan:'Mesin penghapusan NAS belum tersedia pada host.' };
  if (!ID_VALID.test(idAplikasi) || konfirmasiId !== idAplikasi) {
    return { berhasil:false,pesan:'Konfirmasi penghapusan tidak cocok dengan ID aplikasi.' };
  }
  try { return hasilOperasi(await host.hapus({ idAplikasi, konfirmasiId })); }
  catch { return { berhasil:false,pesan:'Penghapusan gagal di host. Instalasi dipertahankan untuk pemeriksaan.' }; }
}
