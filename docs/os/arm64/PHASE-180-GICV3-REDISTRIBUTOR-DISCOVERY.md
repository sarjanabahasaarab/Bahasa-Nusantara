# Phase 180 — Penemuan GIC Redistributor berdasarkan MPIDR

## Tujuan

Menemukan frame GIC Redistributor (GICR) yang benar untuk sebuah PE/CPU berdasarkan seluruh affinity MPIDR (Aff3, Aff2, Aff1, Aff0). Phase ini menambahkan pemindai bounded yang menerima rentang memori GICR dari platform/firmware dan callback pembaca 64-bit.

## Implementasi

- Membaca GICR_TYPER pada offset 0x8 setiap frame.
- Mencocokkan affinity 32-bit dari GICR_TYPER[63:32] dengan MPIDR target.
- Menggunakan stride 128 KiB untuk frame tanpa VLPIS dan 256 KiB ketika bit VLPIS disetel.
- Menghentikan pencarian ketika bit LAST ditemukan.
- Memvalidasi alignment base, rentang minimum, callback, pointer keluaran, affinity MPIDR, dan overflow alamat.
- Mengembalikan status berbeda untuk target tidak ditemukan dan rentang terpotong.

## Batasan yang disengaja

Fungsi ini hanya menemukan alamat frame berdasarkan region yang sudah disediakan. Fungsi ini **tidak** menemukan region GICR dari FDT/ACPI, tidak memetakan MMIO, tidak membangunkan redistributor, tidak mengonfigurasi SGI, dan tidak membuktikan pengiriman IPI atau boot SMP. Integrasi dengan PSCI CPU_ON dan QEMU multi-core tetap menjadi pekerjaan fase berikutnya.

## Pengujian

pengujian/os/uji_arm64_gicv3_redistributor_fase180.c menguji:
- CPU target ditemukan pada frame kedua setelah frame pertama berukuran VLPIS.
- Pencarian berhenti pada LAST dan melaporkan target tidak ditemukan.
- Region yang tidak cukup untuk frame berikutnya dilaporkan terpotong.
- Callback kosong, MPIDR dengan bit non-affinity, dan overflow rentang ditolak.

Workflow ARM64 IRQ/exception scheduler menjalankan pengujian host ini dengan kompilasi C11 -Wall -Wextra -Werror -pedantic.

## Status verifikasi

Status implementasi dan hasil CI harus dibaca dari workflow GitHub Actions pada commit/PR Phase 180. Lulusnya pengujian host tidak sama dengan validasi perangkat GICv3 fisik atau boot multi-core QEMU.
