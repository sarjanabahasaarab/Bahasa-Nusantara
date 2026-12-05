# Phase 187 — Isolasi konteks syscall per-CPU ARM64

## Tujuan

Memastikan router exception yang dipilih melalui TPIDR_EL1 hanya memakai konteks IRQ dan syscall yang secara eksplisit terikat pada CPU aktif.

## Perubahan

- Trampoline per-CPU memvalidasi identitas pointer `router->irq_context` terhadap `cpu->irq_scheduler`.
- Trampoline memvalidasi identitas pointer `router->syscall_context` terhadap `cpu->syscall_service`.
- Ketidaksesuaian konteks ditolak secara fail-closed sebelum callback dijalankan.
- Pengujian memakai dua `nusantara_arm64_user_syscall_service_t` independen, satu per CPU.
- Uji SVC pada CPU0 dan CPU1 membuktikan operasi hanya menyentuh konteks CPU aktif.
- Uji mismatch service/router dan invalid current CPU memastikan tidak ada fallback lintas CPU.

## Kontrak publikasi handler

`nusantara_arm64_exception_set_handler()` merupakan API registrasi setup boot, bukan mekanisme hot-reload. Panggil dari jalur setup primary CPU yang diserialisasi, sebelum exception dibuka atau CPU sekunder di-online-kan. Handler dan konteks yang dipublikasikan harus immutable dan memiliki lifetime sampai seluruh CPU berhenti melakukan dispatch. API ini tidak menjamin penggantian handler atau reclamation konteks secara bersamaan dengan dispatch.

Mode SMP menggunakan satu trampoline global yang diarahkan ke router CPU-local. Router, IRQ scheduler context, syscall service, dan seluruh callback harus disiapkan sebelum CPU ditandai READY dan sebelum interrupt dibuka.

## Validasi

Workflow Phase 187 menjalankan host test dengan `-Wall -Wextra -Werror -pedantic` dan compile freestanding `aarch64-none-elf`.

## Batasan

Phase 187 memperkuat pemilihan konteks dan kontrak lifetime. Ini belum menjadi bukti SMP runtime: secondary CPU boot, sinkronisasi publikasi READY/ONLINE, timer/GIC per-CPU, IPI lintas CPU, serta uji QEMU multi-core tetap wajib sebelum klaim SMP.
