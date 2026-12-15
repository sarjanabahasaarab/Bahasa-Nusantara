# Fase 499 — Descriptor VFS Tetap Valid Setelah Rename

## Perubahan
- VFS memperbarui jalur descriptor terbuka setelah operasi rename berhasil.
- Pemindahan direktori turut memperbarui jalur descriptor seluruh berkas turunannya.
- Descriptor hanya diperbarui untuk handle pada filesystem yang sama.
- Operasi rename yang gagal tidak mengubah jalur descriptor.

## Pengujian
Jalankan:

```sh
npx tsx pengujian/os/uji_vfs_rename_descriptor_fase499.ts
npm run lint
```

Pengujian mencakup rename berkas, pemindahan direktori berisi berkas yang masih terbuka, rename identik, tujuan dengan parent yang tidak ada, dan pencegahan pemindahan direktori ke turunannya.

## Batasan
Perubahan ini menjaga konsistensi descriptor dalam VFS/RamFS. Ini bukan implementasi penyimpanan persisten dan belum membuktikan perilaku backend filesystem perangkat nyata.
