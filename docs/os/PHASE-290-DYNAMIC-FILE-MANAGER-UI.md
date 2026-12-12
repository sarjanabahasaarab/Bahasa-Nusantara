# Fase 290 — Integrasi Grid Dinamis Pengelola Berkas

## Hasil implementasi
- Hit-test pointer kini memakai model grid Fase 289, bukan perulangan enam tile statis.
- Renderer grid baru menghasilkan tile berdasarkan daftar item controller.
- Posisi tile dihitung dari ukuran jendela dan area konten.
- Folder dan berkas mendapat penanda visual berbeda.
- Nama item ditampilkan; seleksi mengikuti indeks item aktual.
- Mendukung daftar controller sampai 128 item, sesuai batas kapasitas metadata saat ini.

## Pengujian
Tes menambahkan 12 berkas ke folder, membangun scene grid, memilih item ke-8 dan item ke-12 melalui koordinat pointer, lalu membangun ulang scene untuk memastikan status seleksi ikut tampil. Workflow memakai C11 ketat dan sanitizer.

## Batasan
- Grid view disediakan sebagai lapisan scene yang harus dipanggil oleh compositor setelah sidebar/toolbar dasar; belum dipanggil otomatis oleh compositor utama.
- Scrollbar dan input roda/geser untuk berpindah halaman belum disediakan. API menerima offset awal per baris agar fase berikutnya dapat menghubungkan scrolling.
- File Manager masih memakai metadata RAM; belum ada pembacaan/penulisan byte ke disk atau penyimpanan Android.
