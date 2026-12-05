# Phase 172 — Integrasi Router ARM64: IRQ Scheduler + Syscall

Status: implementasi pengujian integrasi single-core; menunggu CI.  
Tujuan: membuktikan satu dispatcher exception mengarahkan IRQ ke scheduler dan SVC ke layanan syscall dalam fixture yang sama.

## Perubahan

- Memperluas pengujian host Phase 104 agar memakai `nusantara_arm64_irq_scheduler_prepare()` dan `nusantara_arm64_user_syscall_prepare()`.
- Memasang `nusantara_arm64_exception_router_init()` satu kali sebagai pemilik dispatcher global.
- Mengirim IRQ timer dan IRQ non-timer melalui router yang sama; hasilnya tetap melewati scheduler IRQ.
- Mengirim SVC YIELD melalui router yang sama; callback syscall menerima panggilan dan mengembalikan nilai uji.
- Memastikan vector exception yang tidak didukung ditolak.
- Memperbarui workflow agar mengompilasi dan menguji `exception-router.c` serta `user-syscall.c`, termasuk kompilasi silang AArch64.

## Batasan

Pengujian ini membuktikan integrasi handler dalam satu CPU/host fixture. Ini belum membuktikan jalur boot kernel produksi, interrupt nyata dari GIC pada perangkat fisik, state per-CPU, atau SMP. API syscall masih menyimpan konfigurasi aktif global.

## Kriteria lulus

Workflow `ARM64 IRQ Exception Scheduler Phase 104` harus lulus:
- host integration test menampilkan `Phase 172 ARM64 unified IRQ scheduler + SVC router integration: PASS`;
- uji GICv3 terkait tetap lulus;
- semua sumber C terkait berhasil dikompilasi untuk target AArch64 dengan `-Wall -Wextra -Werror -pedantic`.

Jangan mengaktifkan SMP sebelum state per-CPU, lifecycle konteks, dan pengujian QEMU multi-CPU tersedia.
