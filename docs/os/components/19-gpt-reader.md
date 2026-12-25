# Komponen 19 — Pembaca GPT native

## Tambahan implementasi
`src/runtime/os/components/19-gpt-reader.[ch]` menyediakan validasi header GPT v1.0, CRC32 IEEE untuk header dan array entry, geometri LBA, ukuran tabel dengan batas maksimum, entry aktif, GUID unik, rentang partisi, dan deteksi overlap.

Validasi kini membatasi format header ke posisi GPT standar: primary pada LBA 1 dan backup pada LBA terakhir. Array entry primary harus berada sebelum rentang usable; array backup harus berada sesudah rentang usable dan sebelum header backup. Disk GUID wajib nonzero.

`nus_gpt_pair_validate()` memvalidasi kedua header secara bersamaan: posisi primary/backup harus saling menunjuk, disk GUID dan parameter tabel harus konsisten, kedua array harus lolos CRC secara independen, dan isi array harus identik. Fungsi ini tidak melakukan I/O disk atau alokasi memori; caller memasok dua sektor header dan dua salinan array yang telah dibaca dari perangkat.

## Verifikasi mandiri
Jalankan:
```sh
bash pengujian/os/uji_gpt_reader_native.sh
```

Tes native terintegrasi pada `pengujian/os/uji_20_komponen_native.sh` dan mencakup CRC header/entry, signature/argument, geometri, tabel terpotong, overlap, relasi LBA primary/backup, disk GUID, array yang berbeda, serta array backup dengan CRC salah.

## Batasan
Ini masih komponen validasi, bukan installer. Caller tetap harus membaca protective MBR dan kedua salinan GPT melalui block-device driver, mengalokasikan buffer dengan batas aman, menerapkan kebijakan recovery saat salah satu salinan rusak, serta menjalankan penulisan partisi, formatting, rootfs copy, dan instalasi bootloader. Belum ada penulisan disk di komponen ini.
