# Fase 301 — Jurnal Transaksi Pengelola Berkas

## Tujuan
Menyediakan satu transaksi redo yang ditulis ke media sebelum perubahan diterapkan ke lokasi tujuan.

## Urutan commit
1. Menulis catatan transaksi berisi nomor urut, offset tujuan, panjang data, payload, dan CRC-32.
2. Meminta flush agar catatan jurnal tersimpan lebih dahulu.
3. Menulis payload ke lokasi tujuan dan meminta flush.
4. Menghapus penanda jurnal dan meminta flush.

## Pemulihan
Saat mount, pemanggil menjalankan recovery. Catatan valid yang masih tertinggal diputar ulang (redo), lalu jurnal dibersihkan. Catatan kosong menghasilkan status tidak ada transaksi tertunda. CRC dan batas kapasitas diperiksa sebelum replay.

## Perbaikan regresi Fase 300
Pengujian bitmap mengharapkan empat bit pertama aktif, padahal layout contoh hanya memesan blok 0–1 dan blok bitmap 2. Ekspektasi dikoreksi menjadi tiga bit (0x07); implementasi persistensi tidak mengubah arti layout.

## Batasan
Ini jurnal redo satu transaksi dengan buffer kerja dari pemanggil. Belum ada multi-transaksi, checkpoint, salinan jurnal, lock antar-CPU, atau jaminan atomicity jika perangkat mengabaikan flush/barrier. Integrasi ke semua mutasi file dan driver perangkat nyata menyusul.
