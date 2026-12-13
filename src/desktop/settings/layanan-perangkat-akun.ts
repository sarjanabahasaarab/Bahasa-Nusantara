/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 451 — klien aman untuk API perangkat akun.
 */
export type PlatformPerangkat = 'nusantara' | 'android' | 'ios' | 'windows' | 'macos' | 'linux' | 'web' | 'lainnya';
export interface PerangkatAkun {
  idPerangkat: string;
  namaPerangkat: string;
  platform: PlatformPerangkat;
  versiAplikasi: string | null;
  dibuatPada: string;
  terakhirAktifPada: string;
  kedaluwarsaPada: string;
  perangkatSaatIni: boolean;
}
export interface HasilDaftarPerangkat { sukses: boolean; perangkat: PerangkatAkun[]; pesan?: string }
export interface HasilMutasiPerangkat { sukses: boolean; dicabut?: number; gagal?: number; pesan?: string }
export type TransportPerangkat = (url: string, init: RequestInit) => Promise<Response>;

const PLATFORM: PlatformPerangkat[] = ['nusantara','android','ios','windows','macos','linux','web','lainnya'];
const pesanGalat = (status: number) => status === 401 ? 'Sesi masuk tidak berlaku. Masuk kembali untuk mengelola perangkat.'
  : status === 403 ? 'Permintaan ditolak oleh perlindungan keamanan (CSRF). Muat ulang halaman dan coba lagi.'
  : status === 503 ? 'Layanan pencabutan perangkat sementara tidak tersedia. Tidak ada perubahan yang diasumsikan berhasil.'
  : 'Permintaan perangkat gagal. Periksa koneksi lalu coba lagi.';

export class LayananPerangkatAkun {
  constructor(
    private readonly transport: TransportPerangkat = (url, init) => fetch(url, init),
    private readonly ambilTokenCSRF: () => string | null = tokenCSRFHalaman,
    private readonly awalan = '/api/akun/keamanan/perangkat',
  ) {}

  async daftar(): Promise<HasilDaftarPerangkat> {
    try {
      const response = await this.transport(this.awalan, { method: 'GET', credentials: 'same-origin', headers: { Accept: 'application/json' } });
      const body = await response.json() as Record<string, unknown>;
      if (!response.ok || body.sukses !== true || !Array.isArray(body.perangkat)) {
        return { sukses: false, perangkat: [], pesan: typeof body.pesan === 'string' ? body.pesan : pesanGalat(response.status) };
      }
      const perangkat = body.perangkat.filter(validasiPerangkat);
      return { sukses: true, perangkat };
    } catch {
      return { sukses: false, perangkat: [], pesan: 'Tidak dapat terhubung ke layanan perangkat. Coba periksa ulang.' };
    }
  }

  async cabut(idPerangkat: string): Promise<HasilMutasiPerangkat> {
    if (!idPerangkat || idPerangkat.length > 128) return { sukses: false, pesan: 'Identitas perangkat tidak valid.' };
    return this.mutasi(this.awalan + '/' + encodeURIComponent(idPerangkat), 'DELETE');
  }

  async cabutLainnya(): Promise<HasilMutasiPerangkat> {
    return this.mutasi(this.awalan + '/cabut-lainnya', 'POST');
  }

  private async mutasi(url: string, method: 'POST' | 'DELETE'): Promise<HasilMutasiPerangkat> {
    const csrf = this.ambilTokenCSRF();
    if (!csrf) return { sukses: false, pesan: 'Token keamanan CSRF tidak tersedia. Muat ulang halaman sebelum mencoba lagi.' };
    try {
      const response = await this.transport(url, {
        method, credentials: 'same-origin',
        headers: { Accept: 'application/json', 'X-CSRF-Token': csrf },
      });
      const body = await response.json() as Record<string, unknown>;
      if (!response.ok || body.sukses !== true) {
        return { sukses: false, pesan: typeof body.pesan === 'string' ? body.pesan : pesanGalat(response.status) };
      }
      return {
        sukses: true,
        dicabut: Number.isSafeInteger(body.dicabut) ? body.dicabut as number : undefined,
        gagal: Number.isSafeInteger(body.gagal) ? body.gagal as number : undefined,
        pesan: method === 'POST' ? 'Perangkat lain berhasil dicabut. Sesi ini tetap aktif.' : 'Perangkat berhasil dicabut.',
      };
    } catch {
      return { sukses: false, pesan: 'Koneksi terputus. Status pencabutan belum dapat dipastikan; periksa daftar perangkat kembali.' };
    }
  }
}

function tokenCSRFHalaman(): string | null {
  if (typeof document === 'undefined') return null;
  const meta = document.querySelector<HTMLMetaElement>('meta[name="csrf-token"]');
  const token = meta?.content?.trim();
  return token && token.length <= 4096 ? token : null;
}

function validasiPerangkat(value: unknown): value is PerangkatAkun {
  if (!value || typeof value !== 'object' || Array.isArray(value)) return false;
  const item = value as Record<string, unknown>;
  return typeof item.idPerangkat === 'string' && item.idPerangkat.length > 0 && item.idPerangkat.length <= 128
    && typeof item.namaPerangkat === 'string' && item.namaPerangkat.length <= 160
    && typeof item.platform === 'string' && PLATFORM.includes(item.platform as PlatformPerangkat)
    && (item.versiAplikasi === null || typeof item.versiAplikasi === 'string')
    && typeof item.dibuatPada === 'number' && Number.isFinite(item.dibuatPada)
    && typeof item.terakhirAktifPada === 'number' && Number.isFinite(item.terakhirAktifPada)
    && typeof item.kedaluwarsaPada === 'number' && Number.isFinite(item.kedaluwarsaPada)
    && typeof item.perangkatSaatIni === 'boolean';
}
