# Komponen 19 — Pembaca GPT native

## Tambahan implementasi
`src/runtime/os/components/19-gpt-reader.[ch]` menyediakan validasi header GPT v1.0, CRC32 IEEE untuk header dan array entry, geometri LBA, ukuran tabel dengan batas maksimum, entry aktif, GUID unik, rentang partisi, dan deteksi overlap. Implementasi tidak melakukan I/O disk, alokasi memori, atau penulisan metadata.

## Verifikasi mandiri
Jalankan:
```sh
bash pengujian/os/uji_gpt_reader_native.sh
```

Tes meliputi CRC header dan entry, signature/argument, geometri, tabel terpotong, serta overlap. Ini belum merupakan installer: caller tetap harus membaca primary/backup GPT dari perangkat blok, membandingkan keduanya, memvalidasi protective MBR, dan menjalankan kebijakan recovery.


## Kontrak rentang partisi

`src/runtime/os/components/19-gpt-partition.[ch]` menyediakan pemeriksaan rentang LBA inklusif terhadap batas disk GPT dan pemeriksaan overlap dua rentang. Rentang yang valid dimulai pada LBA 2 atau lebih, tidak terbalik, dan berakhir sebelum LBA header GPT cadangan. Dua rentang yang hanya bersebelahan tidak dianggap overlap.

Tes mandiri `pengujian/os/uji_gpt_partition_range_native.c` mencakup rentang valid, batas usable LBA, rentang terbalik, disk terlalu kecil, overlap, adjacency, dan rentang identik. Tes diintegrasikan ke `pengujian/os/uji_20_komponen_native.sh`.

Batas: helper ini hanya memeriksa aritmetika rentang; bukan allocator partisi, disk writer, formatter filesystem, maupun installer bootloader.
