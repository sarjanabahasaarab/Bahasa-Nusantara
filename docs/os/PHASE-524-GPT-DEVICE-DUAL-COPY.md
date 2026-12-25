# Phase 524 — Pembacaan Dua Salinan GPT dari Perangkat Blok

## Perubahan

`readGptFromDevice()` sekarang membaca header GPT utama pada LBA 1 dan header cadangan pada LBA terakhir perangkat. Kedua tabel entri dibaca secara terpisah menggunakan batas I/O perangkat blok; seluruh isi disk tidak dimuat ke memori.

Sebelum mengembalikan daftar partisi, pembaca memeriksa:

- Protective MBR: signature 0x55AA, satu entri tipe 0xEE mulai LBA 1, ukuran cakupan disk, serta penolakan hybrid MBR.
- Signature, revisi GPT 1.0, ukuran header, reserved field, dan CRC setiap header.
- Posisi header utama/cadangan dan hubungan LBA yang saling menunjuk.
- Disk GUID, rentang usable, jumlah/ukuran entri, dan batas maksimum tabel.
- Posisi tabel utama sebelum area usable serta tabel cadangan sesudah area usable dan sebelum header cadangan.
- CRC tabel entri utama dan cadangan secara independen.
- Kesamaan metadata kedua header dan kesamaan byte kedua tabel entri.
- GUID partisi, rentang partisi, serta overlap antarpartisi.

Operasi ini tetap read-only. Tidak ada pemulihan otomatis dari satu salinan yang rusak dan tidak ada penulisan metadata ke perangkat.

## Pengujian

```sh
npx tsx pengujian/os/uji_gpt_perangkat_fase524.ts
```

Pengujian mencakup citra GPT valid, pembacaan metadata terbatas, overlap partisi, protective MBR hilang/tidak valid, hybrid MBR, CRC header utama/cadangan, CRC tabel utama/cadangan, header yang tidak konsisten, tabel cadangan yang berbeda, overlap partisi, dan short read perangkat.

Workflow `phase570-gpt-overlap-guard.yml` sudah memantau file implementasi dan pengujian ini.

## Batasan yang masih tersisa

Pembaca ini menolak hybrid MBR dan belum menerapkan kebijakan recovery saat hanya satu salinan GPT yang valid. Installer juga belum menyelesaikan filesystem formatting, root filesystem deployment, bootloader installation, atau pengujian instalasi ke perangkat fisik. Semua operasi tulis harus tetap melalui executor GPT dengan identitas target dan persetujuan destruktif eksplisit.
