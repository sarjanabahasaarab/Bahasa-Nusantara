# Fase 500 — Perlindungan Descriptor Saat Penghapusan

## Perubahan
- `unlink` hanya menerima berkas reguler; direktori harus dihapus melalui `rmdir`.
- Penghapusan berkas ditolak selama masih ada descriptor terbuka dari proses mana pun.
- Pemeriksaan descriptor dilakukan pada filesystem yang sama dan mencakup jalur target.
- `rmdir` menolak direktori yang masih memiliki descriptor aktif di dalam cakupan jalurnya.
- Root mount tetap tidak dapat dihapus.

## Pengujian
Jalankan:

```sh
npx tsx pengujian/os/uji_vfs_hapus_descriptor_terbuka_fase500.ts
npm run lint
```

Pengujian mencakup descriptor lintas proses, penutupan descriptor bertahap, penghapusan setelah seluruh descriptor ditutup, pemisahan semantik `unlink` dan `rmdir`, serta perlindungan root.

## Batasan
Kebijakan ini memilih perilaku aman dan sederhana: penghapusan ditolak ketika berkas masih terbuka. Ini belum menerapkan semantik POSIX unlink yang mempertahankan inode sampai descriptor terakhir ditutup, dan belum menguji backend penyimpanan persisten.
