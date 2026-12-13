# Fase 338 — Manajemen Aplikasi di Pusat Pengaturan

## Hasil
- Menambahkan tampilan **Aplikasi terpasang** pada kategori **Aplikasi & Program**.
- Menambahkan kontrak pembacaan inventaris aplikasi melalui `window.nusantaraNative.aplikasi.listar()` pada API host versi 1.
- Memvalidasi ID, nama, versi, ukuran, sumber, status kesehatan, daftar izin, batas jumlah entri, dan keunikan ID sebelum metadata ditampilkan.
- Menyediakan pencarian dan pemuatan ulang inventaris.
- Menampilkan status jujur jika host belum menyediakan layanan atau responsnya tidak valid.

## Batasan operasional
Manajer NAS di sisi runtime sudah memiliki kemampuan inventaris dan audit integritas, tetapi belum ada bukti bahwa runtime itu terhubung ke host desktop. Karena itu halaman ini tidak membaca direktori browser secara langsung dan tidak menampilkan aplikasi contoh sebagai aplikasi terpasang.

Pemasangan `.NAS`, uninstall, pembaruan, perbaikan, dan perubahan izin **belum diaktifkan** dari desktop. Aktivasi memerlukan host package manager yang benar-benar terhubung, validasi tanda tangan penerbit tepercaya, pemeriksaan integritas dan dependensi, batas direktori aman, otorisasi administrator, konfirmasi eksplisit, transaksi/rollback, serta audit.

## Kontrak host
Host API v1 dapat menyediakan:
`window.nusantaraNative.aplikasi.listar()`
Dengan respons `{ berhasil: true, aplikasi: [...] }`. Setiap item wajib memuat `id`, `nama`, `versi`, `ukuranByte`, `sumber`, `status`, dan `izin`. Nilai status yang diterima: `sehat`, `perlu-perhatian`, `tidak-diketahui`.

## Pengujian
`npm run test:desktop-app-manager-v338` memeriksa host tidak tersedia, versi API tidak cocok, inventaris valid, metadata tidak valid, ID duplikat, dan kegagalan host.
