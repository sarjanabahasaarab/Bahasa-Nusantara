# Phase 264 — Penyegaran Judul Jendela

## Tujuan
Menyediakan penanda perubahan judul yang stabil agar aplikasi dan lapisan desktop dapat mengetahui kapan titlebar serta Taskbar perlu diperbarui, tanpa menutup atau membuat ulang jendela.

## Perubahan
- Menambahkan `title_revision` pada metadata setiap jendela.
- Setiap perubahan judul khusus menaikkan nomor revisi; nilai nol dilewati saat penghitung berputar.
- Mengatur judul yang sama berulang kali tidak menaikkan revisi.
- Menambahkan API `nusantara_arm64_window_get_title_revision_v1` untuk membaca token perubahan.
- Renderer titlebar dan Taskbar tetap membaca metadata jendela terbaru setiap kali build dipanggil; konsumen dapat membandingkan revisi untuk menghindari render ulang yang tidak perlu.
- Reset judul ke string kosong juga menghasilkan revisi baru jika sebelumnya ada judul khusus.

## Pengujian
Workflow C11 menguji revisi awal, perubahan judul, judul identik, reset, input salah, ID tidak ditemukan, serta hasil build titlebar dan Taskbar pada jendela yang sama.

## Batasan
- Judul masih printable ASCII maksimal 16 byte sesuai kontrak Phase 263.
- Penanda revisi menyediakan mekanisme deteksi perubahan; belum mengaktifkan event loop atau cache compositor otomatis.
- Belum divalidasi pada framebuffer/perangkat ARM64 fisik.
