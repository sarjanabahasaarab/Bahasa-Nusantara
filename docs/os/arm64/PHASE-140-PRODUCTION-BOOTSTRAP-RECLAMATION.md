# Phase 140 — Production Bootstrap Reclamation

## Tujuan
Memastikan jalur reaper scheduler ARM64 memanggil implementasi produksi `nusantara_arm64_process_bootstrap_destroy`, bukan pengganti yang didefinisikan oleh test.

## Cakupan
- Mengompilasi `process-bootstrap.c` produksi bersama address-space manager, MMU, dan process scheduler.
- Menggunakan allocator frame deterministik untuk menghitung alokasi, pelepasan, frame hidup, dan double-free.
- Menjalankan 70 siklus proses, termasuk perpindahan address space, exit, penolakan reap ketika address space aktif, dan reap setelah tidak aktif.
- Memastikan frame owned dan page-table dilepas oleh destructor produksi, sedangkan frame borrowed tetap dimiliki pemanggil.
- Stub hanya dua dependensi pembuatan proses (ELF load dan persiapan exception frame), karena skenario ini menguji jalur penghancuran, bukan pembuatan ELF.

## Batasan
Allocator masih allocator host deterministik; ini bukan bukti allocator fisik perangkat atau validasi SMP/TLB shootdown.

## Validasi
Workflow `arm64-bootstrap-reclamation-phase140.yml` memakai C11 ketat (`-Wall -Wextra -Werror -pedantic`) dan menjalankan 70 siklus.
