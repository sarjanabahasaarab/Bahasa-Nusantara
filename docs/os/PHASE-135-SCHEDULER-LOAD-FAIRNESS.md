# Phase 135 — Scheduler Load and Fairness Stress Tests

## Tujuan
Memvalidasi perilaku scheduler pada kapasitas task maksimum dan memastikan task dengan prioritas sama memperoleh giliran CPU secara round-robin tanpa starvation pada beban penuh.

## Cakupan pengujian
- Menambahkan 64 task, sesuai kapasitas maksimum scheduler.
- Menolak task ke-65 tanpa mengubah jumlah task.
- Menjalankan 64 tick dengan quantum satu dan memverifikasi seluruh task mendapat dispatch setidaknya sekali.
- Memastikan total dispatch, tick, dan context switch sesuai urutan yang diharapkan.
- Memastikan task yang diterminasi tidak pernah dipilih lagi oleh scheduler dan jumlah task aktif berkurang.

## Batasan
Ini adalah stress contract deterministik pada host C11, bukan benchmark performa perangkat keras. Belum mengukur waktu nyata, throughput nanodetik, kontensi multicore, atau worst-case execution time pada perangkat fisik.

## Validasi
Workflow Phase 135 menggunakan `-std=c11 -Wall -Wextra -Werror -pedantic` untuk kompilasi ketat dan menjalankan skenario beban maksimum.
