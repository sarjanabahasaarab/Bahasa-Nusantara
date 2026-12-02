# Phase 167 — Manifest Pemetaan Identitas Boot ARM64

## Tujuan
Membuat pemeriksaan fail-closed untuk rentang yang wajib tetap dapat diakses setelah MMU EL1 diaktifkan. Konfigurasi TCR yang ada memakai TTBR0 48-bit dan IPS 40-bit, sehingga setiap rentang fisik dibatasi di bawah 1 TiB.

## Wilayah yang dapat diwajibkan
Kernel image, stack, DTB, UART, page tables, metadata PMM, dan workspace FDT. Platform harus memasok alamat dan panjang yang benar-benar berasal dari linker, register boot, atau alokasi statis yang sudah diverifikasi; modul ini tidak menebak batas stack maupun buffer.

## Aturan validasi
- Semua rentang harus page-aligned 4 KiB, nonzero, tanpa overflow.
- Pemetaan harus identitas (VA sama dengan PA).
- Rentang fisik harus berada di bawah batas 40-bit IPS dan VA di bawah batas TTBR0 48-bit.
- Rentang tidak boleh tumpang tindih.
- Setiap role hanya boleh muncul sekali dan semua role pada required mask harus hadir.
- UART wajib menggunakan MAIR AttrIdx 1 Device-nGnRE; wilayah RAM wajib AttrIdx 0 Normal-WBWA.

## Batasan keselamatan
Phase ini hanya membangun manifest tervalidasi. Belum mengalokasikan root/table pages, menulis PTE, melakukan cache/TLB maintenance, mengubah TTBR0, atau mengaktifkan SCTLR.M. Belum dihubungkan ke boot-main karena batas stack, tabel halaman produksi, dan seluruh rentang runtime harus dipasok dari sumber platform yang nyata sebelum transisi MMU aman.

## Pengujian
Workflow mengompilasi C11 dengan -Wall -Wextra -Werror -pedantic dan menguji kelengkapan role, pemetaan non-identitas, atribut UART, overlap, batas alamat fisik, dan argumen invalid.
