/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Kontrak read-only antara UI Pusat Aplikasi dan host NUSANTARA OS.
 * Host wajib memilih direktori internalnya sendiri; UI tidak mengirim jalur arbitrer.
 */
import type { HasilKatalogNAS } from './nas-catalog';
import type { HasilDaftarAplikasiNAS, HasilStatusKesehatanNAS } from './nas-manager';
import type { HasilRiwayatNAS } from './nas-history';

export interface AdapterHostNAS {
  readonly versiKontrak: 1;
  readonly platform: 'pc-x86_64' | 'pc-arm64' | 'mobile-arm64' | 'mobile-x86_64' | 'pengembangan';
  bacaKatalog(): Promise<HasilKatalogNAS>;
  bacaAplikasiTerpasang(): Promise<HasilDaftarAplikasiNAS>;
  periksaKesehatan(): Promise<HasilStatusKesehatanNAS>;
  bacaRiwayatVersi(idAplikasi: string): Promise<HasilRiwayatNAS>;
}

export interface StatusAdapterHostNAS {
  tersedia: boolean;
  adapter?: AdapterHostNAS;
  alasan: string;
}

const PLATFORM_DIDUKUNG = new Set([
  'pc-x86_64',
  'pc-arm64',
  'mobile-arm64',
  'mobile-x86_64',
  'pengembangan',
]);
const OPERASI_WAJIB = [
  'bacaKatalog',
  'bacaAplikasiTerpasang',
  'periksaKesehatan',
  'bacaRiwayatVersi',
] as const;

function tolakAdapter(alasan: string): StatusAdapterHostNAS {
  return { tersedia: false, alasan };
}

/**
 * Memeriksa bentuk adapter tanpa menjalankan operasinya.
 * Getter/Proxy yang melempar dianggap sebagai host tidak tepercaya dan ditolak.
 */
export function periksaAdapterHostNAS(value: unknown): StatusAdapterHostNAS {
  if (!value || (typeof value !== 'object' && typeof value !== 'function')) {
    return tolakAdapter('Host NUSANTARA OS belum menyediakan adapter NAS.');
  }

  try {
    const versi = Reflect.get(value, 'versiKontrak');
    if (versi !== 1) {
      return tolakAdapter('Versi kontrak adapter NAS tidak didukung.');
    }

    const platform = Reflect.get(value, 'platform');
    const platformValid = typeof platform === 'string' && PLATFORM_DIDUKUNG.has(platform);
    const operasiValid = OPERASI_WAJIB.every(nama =>
      typeof Reflect.get(value, nama) === 'function',
    );

    if (!platformValid || !operasiValid) {
      return tolakAdapter('Adapter NAS tidak lengkap atau platform host tidak dikenal.');
    }

    return {
      tersedia: true,
      adapter: value as AdapterHostNAS,
      alasan: 'Adapter host NAS tersedia.',
    };
  } catch {
    return tolakAdapter('Adapter NAS ditolak karena properti host gagal diperiksa.');
  }
}
