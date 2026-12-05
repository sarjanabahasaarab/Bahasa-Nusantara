# Phase 136 — Scheduler Long-Run Stability

## Tujuan
Memeriksa kestabilan scheduler pada operasi berulang, pemulihan setelah seluruh task tidak runnable, dan keamanan penghitung statistik saat mencapai batas integer.

## Skenario
- Menjalankan 4 task dengan quantum satu selama 10.000 tick dan memeriksa fairness round-robin (selisih dispatch maksimum satu).
- Memblokir seluruh task, memastikan scheduler mengembalikan `NO_RUNNABLE_TASK` dan pointer keluaran menjadi NULL, lalu membangunkan task dan memastikan penjadwalan pulih.
- Memulai penghitung statistik dari `UINT64_MAX`, menjalankan tick/preemption, dan memastikan penghitung tetap jenuh tanpa overflow.
- Memeriksa penghitung CPU tick, context switch, preemption, dispatch, waktu tunggu, dan deadline miss.

## Batasan
Pengujian ini adalah kontrak deterministik host C11. Ini bukan pengukuran performa waktu nyata, uji multicore, atau sertifikasi perangkat fisik. Tidak mengubah kebijakan kepemilikan slot task TERMINATED maupun mekanisme reaping.

## Validasi
Workflow khusus menggunakan kompilasi ketat `-std=c11 -Wall -Wextra -Werror -pedantic`, kemudian menjalankan seluruh skenario Phase 136.
