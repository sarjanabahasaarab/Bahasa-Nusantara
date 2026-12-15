/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Host pratinjau WebView untuk proyek Perancang Visual.
 * Merender pohon widget GUI NUSANTARA melalui backend desktop yang ada.
 */
import { AdaptorDesktopWebviewServer } from '../gui';
import { buatAplikasiDariProyekVisual, type AksiKomponenVisual, type HasilBangunGUIVisual } from './native-gui';
import type { ProyekVisual } from './model';

export interface HostPratinjauVisual extends HasilBangunGUIVisual {
  adaptor: AdaptorDesktopWebviewServer;
  mulai(): Promise<string>;
  perbarui(): Promise<void>;
  hentikan(): Promise<void>;
}

/**
 * Menyiapkan server loopback untuk melihat pohon widget hasil perancang visual.
 * Fungsi ini adalah host pratinjau framework, bukan pengganti compiler/runtime
 * atau paket native untuk distribusi aplikasi.
 */
export function buatHostPratinjauVisual(
  proyek: ProyekVisual,
  port: number = 0,
  aksi?: AksiKomponenVisual
): HostPratinjauVisual {
  const hasil = buatAplikasiDariProyekVisual(proyek, aksi);
  const adaptor = new AdaptorDesktopWebviewServer(port);
  let aktif = false;

  return {
    ...hasil,
    adaptor,
    async mulai(): Promise<string> {
      if (!aktif) {
        await adaptor.inisialisasi(hasil.aplikasi.konfigurasi);
        await adaptor.bukaJendela(hasil.jendela);
        aktif = true;
      }
      return `${adaptor.getUrlAktif()}/jendela/${encodeURIComponent(hasil.jendela.id)}`;
    },
    async perbarui(): Promise<void> {
      if (!aktif) throw new Error('Host pratinjau belum dimulai.');
      await adaptor.perbaruiTampilan(hasil.jendela);
    },
    async hentikan(): Promise<void> {
      if (aktif) {
        await adaptor.hancurkan();
        aktif = false;
      }
      hasil.aplikasi.hancurkan();
    },
  };
}
