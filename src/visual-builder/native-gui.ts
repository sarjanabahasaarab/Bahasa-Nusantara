/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Penghubung model Perancang Visual ke GUI Framework native NUSANTARA.
 * Modul ini membangun pohon widget yang dapat diserialisasi oleh backend GUI.
 */
import { AplikasiGUI, GambarWidget, InputTeksWidget, LabelWidget, TombolWidget, WadahWidget } from '../gui';
import type { DataPeristiwaGUI, GayaWidget } from '../gui';
import type { ProyekVisual, KomponenVisual } from './model';

type WidgetVisual = WadahWidget | LabelWidget | TombolWidget | InputTeksWidget | GambarWidget;

export type AksiKomponenVisual = (
  idKomponen: string,
  peristiwa: DataPeristiwaGUI
) => void | Promise<void>;

export interface HasilBangunGUIVisual {
  aplikasi: AplikasiGUI;
  jendela: ReturnType<AplikasiGUI['buatJendela']>;
  akar: WadahWidget;
  widgetPerKomponen: Map<string, WidgetVisual>;
}

/** Menghasilkan gaya dasar yang konsisten dari properti lebar komponen. */
function gayaKomponen(komponen: KomponenVisual): GayaWidget {
  return {
    lebar: komponen.lebar === 'penuh' ? '100%' : 'otomatis',
    padding: 8,
    margin: 4,
  };
}

function idWidget(id: string, indeks: number): string {
  const aman = id.replace(/[^A-Za-z0-9_-]/g, '_').slice(0, 48) || 'komponen';
  return `visual_${indeks}_${aman}`;
}

/**
 * Membuat aplikasi dan jendela GUI dari model proyek visual.
 * Aksi tombol dihubungkan ke callback aplikasi; tanpa callback, tombol
 * tetap merupakan widget GUI yang valid tetapi tidak menjalankan aksi khusus.
 */
export function buatAplikasiDariProyekVisual(
  proyek: ProyekVisual,
  aksi?: AksiKomponenVisual
): HasilBangunGUIVisual {
  const akar = new WadahWidget([], { lebar: '100%', padding: 16, gap: 8 }, 'visual_akar');
  const widgetPerKomponen = new Map<string, WidgetVisual>();

  proyek.komponen.forEach((komponen, indeks) => {
    const id = idWidget(komponen.id, indeks);
    const gaya = gayaKomponen(komponen);
    let widget: LabelWidget | TombolWidget | InputTeksWidget | GambarWidget | WadahWidget;

    switch (komponen.jenis) {
      case 'teks':
        widget = new LabelWidget(komponen.isi, id, gaya);
        break;
      case 'tombol': {
        const tombol = aksi
          ? new TombolWidget(
              komponen.isi,
              (peristiwa: DataPeristiwaGUI) => aksi(komponen.id, peristiwa),
              gaya,
              id
            )
          : new TombolWidget(komponen.isi, id, gaya);
        tombol.setTooltip(komponen.judul);
        widget = tombol;
        break;
      }
      case 'masukan':
        widget = new InputTeksWidget(komponen.isi, '', id, gaya);
        break;
      case 'gambar':
        widget = new GambarWidget(komponen.isi, komponen.judul, undefined, undefined, gaya, id);
        break;
      case 'kartu': {
        const judul = new LabelWidget(komponen.judul, `${id}_judul`, { ukuranFont: 18, beratFont: 'tebal' });
        const isi = new LabelWidget(komponen.isi, `${id}_isi`, { lebar: '100%' });
        widget = new WadahWidget([judul, isi], { ...gaya, padding: 12 }, id);
        break;
      }
      default: {
        const jenis: never = komponen.jenis;
        throw new Error(`Jenis komponen visual tidak didukung: ${jenis}`);
      }
    }

    akar.tambahAnak(widget);
    widgetPerKomponen.set(komponen.id, widget);
  });

  const namaAman = proyek.nama.trim() || 'Aplikasi NUSANTARA';
  const aplikasi = new AplikasiGUI({
    idAplikasi: `nusantara.visual.${namaAman.toLowerCase().replace(/[^a-z0-9]+/g, '-')}`,
    namaAplikasi: namaAman,
    versi: '1.0.0',
    temaAwal: 'sistem',
  });
  const jendela = aplikasi.buatJendela({
    judul: namaAman,
    lebar: 900,
    tinggi: 650,
    lebarMin: 360,
    tinggiMin: 480,
    dapatDiubahUkuran: true,
  });
  jendela.setKonten(akar);

  return { aplikasi, jendela, akar, widgetPerKomponen };
}
