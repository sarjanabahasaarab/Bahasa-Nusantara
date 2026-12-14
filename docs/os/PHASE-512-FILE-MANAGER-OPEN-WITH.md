# Fase 512 — Integrasi Buka dengan Pengelola Berkas

- Pengelola Berkas desktop kini membaca daftar direktori melalui kontrak host native, bukan menampilkan ubin contoh sebagai isi penyimpanan.
- Item berkas dapat dipilih dengan klik atau menu konteks perangkat.
- Aksi **Buka dengan aplikasi bawaan** mengirim jalur berkas ke host; host bertanggung jawab menyelesaikan asosiasi, memeriksa izin dan membuka aplikasi yang benar-benar terpasang.
- Validasi menolak jalur traversal, daftar malformed, duplikasi jalur, ukuran tidak valid, dan respons host yang tidak mengonfirmasi keberhasilan.
- Tanpa layanan native, daftar kosong dan aksi tidak tersedia; tidak ada keberhasilan palsu.

## Batasan
Ini adalah kontrak integrasi UI-host. Host native harus menyediakan implementasi VFS dan dispatcher aplikasi; kontrak TypeScript saja tidak mengimplementasikan driver atau eksekusi aplikasi. Navigasi sidebar bergantung pada jalur yang memang tersedia di VFS.
