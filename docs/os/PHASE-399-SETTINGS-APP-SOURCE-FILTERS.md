# Fase 399 — Filter sumber aplikasi di Pengaturan

## Tujuan
Memudahkan pengguna memilah inventaris aplikasi berdasarkan sumber pemasangan tanpa mengubah sistem.

## Implementasi
- Menambahkan filter Semua sumber, Paket Debian/dpkg, Flatpak, Snap, AppImage, dan Lainnya.
- Kategori sumber dipetakan dari namespace ID host linux.dpkg.*, linux.flatpak.*, linux.snap.*, linux.appimage.* dengan nama sumber sebagai fallback.
- Menampilkan jumlah aplikasi untuk setiap sumber berdasarkan inventaris tervalidasi yang sedang dimuat.
- Pencarian nama, ID, versi, dan sumber tetap bekerja bersamaan dengan filter.
- Filter memakai tombol aksesibel, aria-pressed, dan aria-live untuk jumlah hasil.
- Renderer hanya memfilter data API host; tidak menjalankan perintah sistem.

## Batasan
- Fase ini tidak memasang, menghapus, memperbarui, atau mengubah izin aplikasi.
- Jika inventaris host tidak tersedia, filter tidak ditampilkan dan pesan kegagalan tetap terlihat.
- Jumlah per sumber mencerminkan metadata host, bukan verifikasi independen database paket.

## Pengujian
Jalankan npm run test:desktop-app-source-filters-v399.
