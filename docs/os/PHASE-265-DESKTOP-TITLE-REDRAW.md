# Phase 265 — Penjadwalan Gambar Ulang Saat Judul Jendela Berubah

## Tujuan
Perubahan judul dokumen/aplikasi harus memberi tahu koordinator desktop bahwa tampilan perlu digambar ulang.

## Perubahan
- Menambahkan API `nusantara_arm64_desktop_runtime_set_window_title_v1`.
- API membaca token revisi sebelum dan sesudah memperbarui judul.
- `redraw_pending` diaktifkan hanya jika isi judul benar-benar berubah.
- Judul yang sama tidak memicu gambar ulang palsu.
- Kesalahan ID jendela, argumen kosong, dan judul tidak sah diteruskan sebagai status runtime yang sesuai.

## Batasan
API ini menjadwalkan permintaan gambar ulang pada koordinator; pemilik loop desktop tetap harus memanggil `nusantara_arm64_desktop_runtime_take_redraw_v1` lalu menjalankan renderer/sesi compositor. Akuisisi perangkat keras dan pengujian framebuffer ARM64 fisik tetap di luar fase ini.

## Pengujian
Workflow khusus mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan menguji perubahan judul, judul identik, judul tidak sah, ID tidak dikenal, serta konsumsi sinyal gambar ulang satu kali.
