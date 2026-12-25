# Komponen 09 — Sistem berkas persisten

## Implementasi yang sudah tersedia

Komponen filesystem memiliki implementasi native dan adapter VFS terpisah. Lapisan native mencakup validasi/ekstraksi path, resolusi inode dan direktori, metadata, mount, superblock, inode table, directory record, extent map, file-data I/O, namespace mutation, serta redo journal. Jalur pengujian terkait berada pada `pengujian/os/` dan `scripts/test-filesystem-*.sh`.

## Batas status

Keberadaan primitive dan tes host tidak membuktikan filesystem sudah siap dipakai sebagai root filesystem bootable. Integrasi penuh dengan block driver kernel, kebijakan permission pada seluruh syscall, crash recovery pada media fisik, fsck, dan persistensi setelah reboot masih harus dibuktikan melalui integrasi kernel, QEMU, dan hardware.

## Perubahan kontrak path

`09-filesystem-path.[ch]` menyediakan validasi path absolut, ekstraksi komponen sebagai slice tanpa alokasi, dan pengambilan parent path sebagai slice. Pengujian native memverifikasi root, path satu/bertingkat, trailing slash, traversal, separator ganda, karakter kontrol, NUL tertanam, batas panjang, serta jaminan output tidak berubah ketika hasil bukan sukses.

Jalankan `bash pengujian/os/uji_path_resolve.sh` untuk membangun seluruh primitive komponen native bersama uji resolusi path. Workflow `20-komponen-native.yml` juga menjalankan tes tersebut.

## Kriteria integrasi berikutnya

1. Hubungkan block-device driver kernel dengan mount dan journal native.
2. Pastikan pemulihan journal berjalan sebelum namespace diekspos setelah boot.
3. Tegakkan permission dan capability pada setiap jalur syscall/VFS.
4. Uji kegagalan daya/partial write, remount, dan persistensi pada image disk QEMU.
5. Catat model perangkat dan log sebelum menyatakan dukungan hardware.

## Bukti dan batas klaim

Perubahan pengujian kontrak path native ini menambah cakupan untuk helper slice; perubahan ini tidak mengklaim bahwa seluruh filesystem, driver penyimpanan, atau recovery sudah selesai.
