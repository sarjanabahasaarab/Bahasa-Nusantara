/**
 * Fase 334 — adapter aman dari desktop web ke jembatan host NUSANTARA.
 * Host native harus menyediakan API yang tervalidasi; tanpa host adapter tidak dibuat.
 */
import type { KontrakHostNativeV1 } from './kontrak-host-native';
import {
  type KapabilitasPengaturan,
  type NilaiPengaturan,
  type PengaturanAdapter,
  type PengaturanKunci,
  type StatusLayanan,
} from './layanan-pengaturan';

export interface JembatanPengaturanNative {
  bacaKapabilitas(): Promise<unknown>;
  baca(kunci: PengaturanKunci): Promise<unknown>;
  terapkan(kunci: PengaturanKunci, nilai: NilaiPengaturan): Promise<unknown>;
  berlangganan?(pendengar: (perubahan: unknown) => void): () => void;
}

export interface HostNusantaraNative extends KontrakHostNativeV1 {
  pengaturan: JembatanPengaturanNative;
}

const kunciValid: PengaturanKunci[] = [
  'wifi', 'bluetooth', 'volume', 'kunci-layar', 'notifikasi',
  'skala-tampilan', 'nama-pengguna',
];

function validasiNilai(kunci: PengaturanKunci, nilai: unknown): nilai is NilaiPengaturan {
  if (kunci === 'wifi' || kunci === 'bluetooth' || kunci === 'kunci-layar' || kunci === 'notifikasi') {
    return typeof nilai === 'boolean';
  }
  if (kunci === 'volume') return typeof nilai === 'number' && Number.isFinite(nilai) && nilai >= 0 && nilai <= 100;
  if (kunci === 'skala-tampilan') return typeof nilai === 'string' && ['90%', '100%', '110%', '125%'].includes(nilai);
  return kunci === 'nama-pengguna' && typeof nilai === 'string' && nilai.trim().length > 0 && nilai.length <= 40;
}

function normalisasiKapabilitas(data: unknown): KapabilitasPengaturan {
  if (!data || typeof data !== 'object' || Array.isArray(data)) return {};
  const hasil: KapabilitasPengaturan = {};
  for (const kunci of kunciValid) {
    const nilai = (data as Record<string, unknown>)[kunci];
    if (typeof nilai === 'boolean') hasil[kunci] = nilai;
  }
  return hasil;
}

function normalisasiStatus(kunci: PengaturanKunci, data: unknown): StatusLayanan<NilaiPengaturan> {
  if (!data || typeof data !== 'object') {
    return { berhasil: false, kode: 'LAYANAN_GAGAL', pesan: 'Respons host native tidak valid.' };
  }
  const respons = data as Record<string, unknown>;
  if (respons.berhasil === true && validasiNilai(kunci, respons.nilai)) {
    return { berhasil: true, nilai: respons.nilai };
  }
  if (respons.berhasil === false && typeof respons.pesan === 'string') {
    const kode = respons.kode;
    if (kode === 'TIDAK_DIDUKUNG' || kode === 'NILAI_TIDAK_VALID' || kode === 'LAYANAN_GAGAL') {
      return { berhasil: false, kode, pesan: respons.pesan.slice(0, 240) };
    }
  }
  return { berhasil: false, kode: 'LAYANAN_GAGAL', pesan: 'Respons host native tidak sesuai kontrak.' };
}

export class AdapterPengaturanNative implements PengaturanAdapter {
  constructor(private readonly host: JembatanPengaturanNative) {}

  async bacaKapabilitas(): Promise<KapabilitasPengaturan> {
    return normalisasiKapabilitas(await this.host.bacaKapabilitas());
  }

  async baca(kunci: PengaturanKunci): Promise<StatusLayanan<NilaiPengaturan>> {
    return normalisasiStatus(kunci, await this.host.baca(kunci));
  }

  async terapkan(kunci: PengaturanKunci, nilai: NilaiPengaturan): Promise<StatusLayanan<NilaiPengaturan>> {
    if (!validasiNilai(kunci, nilai)) {
      return { berhasil: false, kode: 'NILAI_TIDAK_VALID', pesan: 'Nilai tidak sesuai kontrak host.' };
    }
    return normalisasiStatus(kunci, await this.host.terapkan(kunci, nilai));
  }

  berlangganan(pendengar: (kunci: PengaturanKunci, nilai: NilaiPengaturan) => void): () => void {
    if (!this.host.berlangganan) return () => undefined;
    return this.host.berlangganan(perubahan => {
      if (!perubahan || typeof perubahan !== 'object') return;
      const data = perubahan as Record<string, unknown>;
      if (typeof data.kunci !== 'string' || !kunciValid.includes(data.kunci as PengaturanKunci)) return;
      const kunci = data.kunci as PengaturanKunci;
      if (validasiNilai(kunci, data.nilai)) pendengar(kunci, data.nilai);
    });
  }
}

/** Mengembalikan undefined jika dijalankan di browser biasa atau versi host tidak cocok. */
export function buatAdapterPengaturanNative(host?: HostNusantaraNative): AdapterPengaturanNative | undefined {
  const kandidat: HostNusantaraNative | KontrakHostNativeV1 | undefined =
    host ?? (typeof window !== 'undefined' ? window.nusantaraNative : undefined);
  if (!kandidat || kandidat.versiApi !== 1 || !kandidat.pengaturan) return undefined;
  const api = kandidat.pengaturan as JembatanPengaturanNative;
  if (typeof api.bacaKapabilitas !== 'function' || typeof api.baca !== 'function' || typeof api.terapkan !== 'function') {
    return undefined;
  }
  return new AdapterPengaturanNative(api);
}
