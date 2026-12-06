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

export function periksaAdapterHostNAS(value: unknown): StatusAdapterHostNAS {
  if (!value || typeof value !== 'object') {
    return { tersedia: false, alasan: 'Host NUSANTARA OS belum menyediakan adapter NAS.' };
  }
  const kandidat = value as Partial<AdapterHostNAS>;
  if (kandidat.versiKontrak !== 1) {
    return { tersedia: false, alasan: 'Versi kontrak adapter NAS tidak didukung.' };
  }
  const platformValid = ['pc-x86_64', 'pc-arm64', 'mobile-arm64', 'mobile-x86_64', 'pengembangan'].includes(String(kandidat.platform));
  const operasiValid = ['bacaKatalog', 'bacaAplikasiTerpasang', 'periksaKesehatan', 'bacaRiwayatVersi']
    .every(nama => typeof Reflect.get(value, nama) === 'function');
  if (!platformValid || !operasiValid) {
    return { tersedia: false, alasan: 'Adapter NAS tidak lengkap atau platform host tidak dikenal.' };
  }
  return {
    tersedia: true,
    adapter: kandidat as AdapterHostNAS,
    alasan: 'Adapter host NAS tersedia.',
  };
}
