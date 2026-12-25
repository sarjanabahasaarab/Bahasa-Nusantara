# Komponen 19 — Pembaca GPT native

## Tambahan implementasi
`src/runtime/os/components/19-gpt-reader.[ch]` menyediakan validasi header GPT v1.0, CRC32 IEEE untuk header dan array entry, geometri LBA, ukuran tabel dengan batas maksimum, entry aktif, GUID unik, rentang partisi, dan deteksi overlap. Implementasi tidak melakukan I/O disk, alokasi memori, atau penulisan metadata.

## Verifikasi mandiri
Jalankan:
```sh
bash pengujian/os/uji_gpt_reader_native.sh
```

Tes meliputi CRC header dan entry, signature/argument, geometri, tabel terpotong, serta overlap. Ini belum merupakan installer: caller tetap harus membaca primary/backup GPT dari perangkat blok, membandingkan keduanya, memvalidasi protective MBR, dan menjalankan kebijakan recovery.
