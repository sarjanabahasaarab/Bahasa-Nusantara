/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Pengujian model Perancang Aplikasi Visual NUSANTARA.
 */
import { buatIdKomponen, buatKodeNusantara, KOMPONEN_AWAL, ProyekVisual, validasiProyekVisual } from '../../src/visual-builder/model';
let total = 0;
function pastikan(kondisi: boolean, pesan: string): void { total++; if (!kondisi) throw new Error(`[GAGAL] ${pesan}`); console.log(`[LULUS] ${pesan}`); }
const proyek: ProyekVisual = { versi: 1, nama: 'Aplikasi Saya!', komponen: KOMPONEN_AWAL };
const kode = buatKodeNusantara(proyek);
pastikan(buatIdKomponen('tombol', 2) === 'tombol-2', 'ID komponen dibuat konsisten');
pastikan(kode.startsWith('program AplikasiSaya\n'), 'Nama program dinormalisasi dan kode memakai baris baru');
pastikan(kode.includes('tampilkan("Selamat datang di NUSANTARA")'), 'Komponen teks menjadi perintah tampilkan');
pastikan(kode.includes('// Tombol: Tombol'), 'Komponen tombol memiliki komentar deklaratif');
pastikan(kode.includes('// Kartu: Kartu informasi'), 'Komponen kartu tercermin dalam kode');
pastikan(validasiProyekVisual(proyek), 'Proyek versi 1 yang valid diterima');
pastikan(!validasiProyekVisual({ versi: 2, nama: 'lama', komponen: [] }), 'Versi proyek yang tidak didukung ditolak');
pastikan(!validasiProyekVisual({ versi: 1, nama: 'rusak', komponen: [{ id: 'x', jenis: 'skrip', judul: 'X', isi: '', lebar: 'penuh' }] }), 'Jenis komponen di luar daftar ditolak');
const kodeAman = buatKodeNusantara({ versi: 1, nama: 'Aman', komponen: [{ id: 't1', jenis: 'tombol', judul: 'Tombol', isi: 'aksi\nselesai', lebar: 'penuh' }] });
pastikan(!kodeAman.includes('aksi\nselesai'), 'Baris baru pada isi komponen tidak dapat menyisipkan baris kode');
console.log(`\nTotal pengujian: ${total} — seluruhnya lulus.`);
