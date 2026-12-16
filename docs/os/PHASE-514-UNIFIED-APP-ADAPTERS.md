# Fase 514 — Fondasi adapter Manajemen Aplikasi Terpadu

## Cakupan
- Menambahkan kontrak host native untuk melaporkan adapter per platform dan format paket.
- Memvalidasi ID, platform, format, status, operasi, duplikasi, dan batas metadata sebelum ditampilkan.
- Menyediakan panel status adapter di Manajemen Aplikasi.
- Operasi yang dilaporkan hanya metadata kemampuan; UI tidak mengeksekusi pemasangan/penghapusan.

## Keamanan dan batasan
Host adalah sumber kebenaran. Adapter yang tidak tersedia tidak boleh menampilkan operasi aktif. Host wajib melakukan verifikasi tanda tangan/penerbit, integritas, dependensi, izin pengguna/administrator, staging atomik, jurnal transaksi, audit, dan pemulihan. Menyebut format atau adapter tidak berarti runtime Windows/macOS/Android telah tersedia. Tidak ada fallback simulasi.

## Pengujian
`npx tsx pengujian/desktop/uji_adapter_aplikasi_terpadu_fase514.ts`
