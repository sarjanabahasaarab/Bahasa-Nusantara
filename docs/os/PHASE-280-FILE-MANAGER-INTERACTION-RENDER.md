# Phase 280 — Tampilan Interaksi Pengelola Berkas

## Perubahan
- Menambahkan pembangun overlay framebuffer untuk status pilihan item, menu konteks, dan dialog konfirmasi.
- Pilihan diberi penanda warna emas yang konsisten dengan identitas visual NUSANTARA.
- Menu konteks membedakan pilihan tunggal dan banyak pilihan.
- Dialog konfirmasi menampilkan tombol visual BATAL dan HAPUS.
- Menggambar tidak menjalankan operasi hapus; event dispatcher tetap harus memanggil API batal/konfirmasi dari Phase 279.
- Menambahkan uji C11 dan workflow sanitizer.

## Integrasi
Pembangun menerima model interaksi Pengelola Berkas dan menghasilkan perintah gambar lokal-jendela. Runtime/renderer menggabungkan perintah ini setelah scene dasar Pengelola Berkas dan menerjemahkan koordinat lokal ke posisi jendela.

## Batasan
- Tahap ini menghasilkan overlay draw-command, belum mendaftarkan koordinat klik mouse/touch/keyboard ke event dispatcher.
- Slot highlight saat ini dipetakan ke enam tile contoh scene Phase 273; daftar VFS yang lebih panjang memerlukan tata letak daftar/paginasi dinamis.
- Tombol dialog adalah elemen visual; pemetaan klik BATAL/HAPUS perlu dilakukan oleh input dispatcher.
- Data dan penghapusan masih metadata RAM, belum I/O disk/FAT/penyimpanan Android.
