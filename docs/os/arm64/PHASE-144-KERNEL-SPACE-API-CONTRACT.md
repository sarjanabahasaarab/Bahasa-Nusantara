# Phase 144 — Kernel Address-Space API Contract

## Tujuan
Memperkuat regresi API yang diperkenalkan pada Phase 143: satu address-space kernel per manager, root kernel harus berasal dari objek kernel terdaftar, dan objek kernel tidak boleh dihancurkan melalui jalur penghancuran proses.

## Pengujian otomatis
Workflow `arm64-kernel-space-api-phase144.yml` mengompilasi implementasi C dengan strict C11 (`-Wall -Wextra -Werror -pedantic`) lalu menjalankan kontrak berikut:
- pembuatan objek kernel pertama berhasil;
- pembuatan objek kernel kedua ditolak tanpa mengubah manager;
- root proses dan root fisik tak terdaftar ditolak sebagai root kernel;
- root dari objek kernel terdaftar diterima;
- objek kernel tidak dapat dihancurkan, termasuk setelah diaktifkan;
- address space proses tetap dapat dihancurkan.

## Batasan penting
Phase ini menguji kontrak API, bukan membuktikan bahwa entry boot AArch64 produksi telah menginisialisasi manager dan membuat objek kernel. Entry `image.S` saat ini adalah jalur boot minimal yang mengatur EL1, stack, UART, lalu berhenti; belum menghubungkan allocator frame, MMU translation root, dan manager address-space produksi. Karena itu Phase 144 **tidak** diklaim sebagai integrasi boot ARM64 atau validasi hardware. Langkah integrasi memerlukan rancangan allocator/frame database dan pemetaan identitas/virtual kernel yang konsisten sebelum TTBR0_EL1 diaktifkan.
