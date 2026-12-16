# Phase 521 — Batas sumber daya dan validasi metadata RamFS

## Perubahan

RamFS sekarang membatasi ukuran satu berkas agar penulisan sparse dengan offset besar tidak langsung meminta alokasi TypedArray yang sangat besar.

- Batas bawaan: 64 MiB per berkas.
- Batas dapat dikonfigurasi melalui argumen kedua konstruktor `new RamFS(rootPath, maxFileSizeBytes)`.
- Rentang konfigurasi: 1 byte sampai 1 GiB.
- Penulisan yang melewati batas ditolak sebelum alokasi dan tidak mengubah isi berkas yang sudah ada.
- `create()` menolak tipe entri yang tidak dikenal serta mode izin yang bukan bilangan bulat aman atau berada di luar `0o0000..0o7777`.

Contoh:

```ts
const ramfs = new RamFS('/', 128 * 1024 * 1024); // maksimum 128 MiB per berkas
```

## Batas dan pertimbangan

Batas ini berlaku per berkas, bukan kuota total seluruh RamFS. Pengendalian total kapasitas RAMFS dan tekanan memori lintas berkas memerlukan kebijakan quota tersendiri. Implementasi ini tidak menyamakan validasi metadata dengan enforcement izin akses; enforcement akses tetap menjadi tanggung jawab lapisan capability/VFS.

## Pengujian

```bash
npx tsx pengujian/os/uji_ramfs_batas_io_fase496.ts
npx tsx pengujian/os/uji_ramfs_validasi_jalur_fase497.ts
npx tsx pengujian/os/uji_ramfs_batas_ukuran_metadata_fase521.ts
```

Workflow regresi Phase 496 juga menjalankan pengujian baru Phase 521.
