# Phase 592 — Proteksi alias kontrol formatter filesystem v3

## Temuan
Workspace formatter v3 sebelumnya memeriksa alias antar-buffer workspace, tetapi tidak menolak buffer yang menimpa struktur kontrol milik pemanggil (`durable`, descriptor block device, target, authorization, atau layout).

Karena struktur tersebut masih dibaca setelah workspace mulai diinisialisasi, alias dapat merusak geometri atau data otorisasi sebelum operasi format selesai. Guard alias antar-buffer saja belum cukup.

## Perbaikan
- Semua rentang workspace yang benar-benar ditulis sekarang diperiksa terhadap struktur kontrol di atas.
- Kondisi overlap ditolak dengan `NUS_FS_V3_FORMAT_ALIAS` sebelum `memset` workspace dan sebelum operasi tulis perangkat.
- Uji menempatkan bitmap workspace di atas struktur layout dan payload scratch di atas authorization. Kedua kasus harus ditolak tanpa menambah hitungan write dan tanpa mengubah layout.

## Validasi
Workflow pengujian formatter v3 akan menjalankan build C ketat (`-Wall -Wextra -Werror -pedantic`) dan uji format/mount yang sudah ada. Pengujian fisik media tetap diperlukan.
