# Fase 396 — Inventaris aplikasi Linux hanya-baca

## Implementasi
Host WebKitGTK Linux kini menerbitkan `window.nusantaraNative.aplikasi.listar()`. Metode itu menggunakan allowlist internal untuk memanggil `dpkg-query -W` dengan argumen tetap, tanpa shell dan tanpa menerima program atau argumen dari renderer.

Hasil mengikuti kontrak inventaris NUSANTARA:
- ID dinormalisasi dengan awalan `linux.`.
- Nama dan versi paket dibatasi panjangnya.
- Maksimal 2.000 entri dan ID duplikat dilewati.
- Ukuran belum disediakan sehingga bernilai `null`.
- Status ditandai `tidak-diketahui`; inventaris paket bukan audit kesehatan aplikasi.
- Sumber dicatat sebagai `dpkg`.

## Batasan keamanan dan fungsi
- Fitur ini hanya membaca katalog paket Debian/Ubuntu yang menyediakan `dpkg-query`.
- Ini bukan daftar seluruh aplikasi Flatpak, Snap, AppImage, atau aplikasi portabel.
- Tidak ada operasi instalasi, pembaruan, atau penghapusan aplikasi.
- Tidak ada path executable atau perintah bebas yang diterima dari renderer.
- Jika katalog dpkg tidak tersedia, host mengembalikan status gagal tanpa mengubah sistem.

## Validasi
Workflow Linux WebKitGTK menjalankan pengujian kontrak inventaris, kompilasi C, dan smoke test host. Hasil CI tetap harus diperiksa setelah workflow berjalan.
