/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Regresi pemetaan opsi gambar pada modul standar GUI.
 */
import { GambarWidget } from '../../src/gui';
import { buatBilangan, buatPeta, buatTeks } from '../../src/interpreter/nilai';
import type { NilaiRuntime } from '../../src/interpreter/nilai';
import { buatEksporGUI } from '../../src/stdlib/gui';

const ekspor = buatEksporGUI();
const pembuat = ekspor.get('buatGambar') as any;
if (!pembuat || typeof pembuat.eksekusi !== 'function') {
  throw new Error('Ekspor ui.buatGambar tidak tersedia');
}
const opsi = buatPeta(new Map<string, NilaiRuntime>([
  ['teksAlt', buatTeks('Logo NUSANTARA')],
  ['lebar', buatBilangan(240)],
  ['tinggi', buatBilangan(120)],
]));
const hasil = pembuat.eksekusi([buatTeks('aset/logo.svg'), opsi]);
const widget = (hasil as any).__widget as GambarWidget;
if (!(widget instanceof GambarWidget)) throw new Error('Factory tidak menghasilkan GambarWidget');
if (widget.sumber !== 'aset/logo.svg') throw new Error('Sumber gambar tidak dipetakan');
if (widget.teksAlternatif !== 'Logo NUSANTARA') throw new Error('Teks alternatif tidak dipetakan');
if (widget.lebar !== 240 || widget.tinggi !== 120) throw new Error('Dimensi gambar tidak dipetakan');
console.log('[LULUS] Factory GUI memetakan sumber, teks alternatif, dan dimensi gambar dengan benar.');
