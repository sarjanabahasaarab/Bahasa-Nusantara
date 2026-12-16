# Phase 214 — Host per-CPU identity isolation

## Tujuan
Membuat host test dapat memodelkan beberapa PE/CPU secara paralel tanpa
mencampur identitas per-CPU antar-thread.

## Temuan
Implementasi non-AArch64 sebelumnya menyimpan CPU aktif pada satu pointer
global proses. Dua host thread yang mensimulasikan CPU berbeda dapat saling
menimpa pointer tersebut. Ini membuat pengujian paralel identitas CPU tidak
merepresentasikan semantik CPU-local pada target ARM64.

## Perubahan
- Ganti shim host menjadi `_Thread_local`; jalur AArch64 tetap menggunakan
  `TPIDR_EL1` tanpa perubahan.
- Tambahkan uji dua thread yang memasang dua objek per-CPU berbeda secara
  bersamaan, lalu memverifikasi bahwa accessor masing-masing thread tetap
  menunjuk objeknya sendiri.
- Tambahkan pemeriksaan bahwa thread utama tidak mewarisi state worker.
- Tambahkan workflow host test dan kompilasi silang freestanding AArch64.

## Batasan
Ini memperbaiki model host untuk pengujian paralel. Ini bukan bukti bahwa dua
PE ARM64 telah boot, menerima SGI, atau menjalankan scheduler di QEMU `-smp 2`.
