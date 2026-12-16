# Fase 501 — Unmount Aman dengan Descriptor Aktif

## Perubahan
- VFS menolak unmount jika masih ada descriptor terbuka pada instance filesystem terkait.
- Pemeriksaan mencakup semua proses, bukan hanya proses pemanggil.
- Setelah proses menutup seluruh descriptor melalui `closeAllForProcess`, unmount dapat dilakukan.
- Jika satu instance filesystem dipasang pada beberapa prefix, backend hanya di-unmount setelah mount terakhir dilepas.

## Pengujian
Jalankan:

```sh
npx tsx pengujian/os/uji_vfs_unmount_descriptor_fase501.ts
npm run lint
```

Pengujian mencakup penolakan unmount dengan descriptor aktif, akses data yang tetap berjalan, pembersihan descriptor saat proses berakhir, dan pemakaian satu instance filesystem pada beberapa mount.

## Batasan
Ini mengatur siklus hidup mount dan descriptor pada VFS. Ini belum menyimpan descriptor lintas reboot—descriptor memang merupakan sumber daya runtime dan harus dibuka kembali setelah sistem dimulai ulang.
