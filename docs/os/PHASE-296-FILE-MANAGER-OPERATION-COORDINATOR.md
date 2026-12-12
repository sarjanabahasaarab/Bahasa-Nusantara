# Fase 296 — Koordinator Operasi Pengelola Berkas

## Tujuan
Menyatukan operasi controller dengan sinkronisasi state UI sehingga perubahan daftar tidak meninggalkan pilihan dan posisi gulir yang kedaluwarsa.

## Implementasi
- `coordinator_refresh_v1`: refresh daftar direktori kemudian sinkronkan pilihan dan gulir.
- `coordinator_dispatch_v1`: jalankan COPY/MOVE/RENAME/DELETE untuk satu item, kosongkan pilihan setelah berhasil, tutup menu/konfirmasi, lalu sinkronkan gulir.
- `coordinator_confirm_delete_v1`: jalankan konfirmasi hapus multi-pilihan melalui interaksi, lalu sinkronkan state dan batas gulir.
- Operasi gagal tidak menghapus pilihan sehingga pengguna masih dapat memperbaiki tujuan atau mencoba lagi.

## Pengujian
Workflow Fase 296 menggunakan C11 strict, `-Wall -Wextra -Werror -pedantic`, AddressSanitizer, dan UndefinedBehaviorSanitizer. Skenario mencakup refresh, salin, hapus terkonfirmasi, pembersihan pilihan, sinkronisasi jumlah item, dan input viewport tidak valid.

## Batasan
- Operasi controller masih menyentuh metadata RAM, bukan isi byte berkas pada disk.
- Koordinator harus dipanggil oleh event bridge/runtime; belum menggantikan seluruh event loop desktop.
- COPY/MOVE/RENAME satu item per pemanggilan; hapus multi-pilihan mengikuti implementasi interaksi sebelumnya dan belum transaksional.
- Penelusuran folder masih perlu integrasi eksplisit dengan sumber VFS/disk yang sebenarnya.
