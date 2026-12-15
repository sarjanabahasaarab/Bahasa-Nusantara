/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Pengujian model dan generator aplikasi visual NUSANTARA.
 */
import { buatIdKomponen, buatKodeNusantara, KOMPONEN_AWAL, ProyekVisual, validasiProyekVisual } from '../../src/visual-builder/model';

let total = 0;
function pastikan(kondisi: boolean, pesan: string): void {
  total++;
  if (!kondisi) throw new Error(`[GAGAL] ${pesan}`);
  console.log(`[LULUS] ${pesan}`);
}

const proyek: ProyekVisual = { versi: 1, nama: 'Aplikasi Saya!', komponen: KOMPONEN_AWAL };
const kode = buatKodeNusantara(proyek);

pastikan(buatIdKomponen('tombol', 2) === 'tombol-2', 'ID komponen dibuat konsisten');
pastikan(kode.startsWith('gunakan "gui" sebagai ui\n'), 'Sumber memuat modul GUI resmi');
pastikan(kode.includes('ui.buatAplikasi(') && kode.includes('aplikasi.jalankan()'), 'Sumber membentuk dan menjalankan aplikasi GUI');
pastikan(kode.includes('ui.buatLabel("Selamat datang di NUSANTARA"'), 'Komponen teks dibuat sebagai label GUI');
pastikan(kode.includes('ui.buatKolom(') && kode.includes('wadah.tambahAnak('), 'Komponen disusun dalam pohon tata letak');
pastikan(kode.includes('ui.buatTombol("Mulai sekarang", saatKlikKomponen3'), 'Tombol terhubung dengan fungsi penangan klik');
pastikan(kode.includes('fungsi saatKlikKomponen3()'), 'Fungsi aksi tombol dibuat dalam sintaks NUSANTARA');
pastikan(kode.includes('ui.buatKolom([], { id:'), 'Kartu dibangun sebagai kontainer GUI dengan anak');
pastikan(validasiProyekVisual(proyek), 'Proyek versi 1 yang valid diterima');
pastikan(!validasiProyekVisual({ versi: 2, nama: 'lama', komponen: [] }), 'Versi proyek yang tidak didukung ditolak');
pastikan(!validasiProyekVisual({ versi: 1, nama: 'rusak', komponen: [{ id: 'x', jenis: 'skrip', judul: 'X', isi: '', lebar: 'penuh' }] }), 'Jenis komponen di luar daftar ditolak');

const kodeAman = buatKodeNusantara({ versi: 1, nama: 'Aman', komponen: [{ id: 't1', jenis: 'tombol', judul: 'Tombol', isi: 'aksi\nselesai', lebar: 'penuh' }] });
pastikan(kodeAman.includes('aksi\\nselesai'), 'Teks tombol di-escape dan tidak menyisipkan baris kode');

console.log(`\nTotal pengujian: ${total} — seluruhnya lulus.`);
