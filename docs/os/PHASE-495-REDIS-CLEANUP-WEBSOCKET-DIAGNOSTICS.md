# Fase 495 — Penutupan klien Redis dan diagnostik handshake

## Temuan CI setelah Fase 494
- Pemeriksaan statis berhasil.
- Pengujian otomatis menemukan dua kegagalan handshake WebSocket pada suite Fase 34.
- Uji Redis nyata Fase 475 mencapai tahap pembersihan, tetapi proses berakhir dengan unsettled top-level await ketika menunggu `QUIT` dari klien yang sedang menyambung ulang setelah Redis direstart.

## Perubahan
- Pembersihan klien Redis Fase 475 menggunakan `destroy()` untuk menutup koneksi segera setelah skenario restart selesai. Ini menghindari penantian perintah `QUIT` pada koneksi yang sedang reconnecting.
- Mempertegas pesan kegagalan pada uji handshake agar kontrak HTTP 503 saat autentikasi wajib tanpa autentikator lebih jelas.

## Status validasi
Perubahan ini belum dianggap lulus sampai GitHub Actions mengulang pengujian Redis dan suite WebSocket. Kegagalan handshake yang tercatat tetap perlu diverifikasi pada CI berikutnya; perubahan pesan assertion bukan klaim bahwa akar masalah handshake sudah selesai.

## Batasan
Tidak ada perubahan yang menurunkan kewajiban autentikasi. Server harus tetap menolak handshake jika autentikasi diwajibkan tetapi autentikator tidak tersedia.
