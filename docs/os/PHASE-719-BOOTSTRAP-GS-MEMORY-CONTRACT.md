# Fase 719 — Kontrak memori bootstrap GS x86_64

## Hasil audit

- CPU_LOCAL_BASE = 0x00251000 untuk IA32_GS_BASE.
- CPU_LOCAL_SYSCALL_STACK_TOP = 0x00250000.
- Stack syscall dicadangkan pada [0x0024c000, 0x00250000), sepanjang 16 KiB.
- Halaman data GS dicadangkan pada [0x00251000, 0x00252000), sepanjang 4 KiB.
- GS:[0] menyimpan stack top; GS:[8] menyimpan user RSP saat entry.
- Kedua reservasi masuk ke BOOTSTRAP_PHYSICAL_MEMORY_RESERVATIONS melalui BOOTSTRAP_CPU_LOCAL_RESERVATIONS.

## Pengujian

uji_bootstrap_gs_memory_contract_fase719.ts memeriksa konsistensi reservasi, ukuran dan alignment, penulisan GS_BASE/KERNEL_GS_BASE, serta akses GS:[0]/GS:[8] pada binary bootstrap yang dihasilkan.

## Batasan

Ini membuktikan kontrak struktural dan manifest reservasi, bukan pemetaan hardware aktual pada semua address space. Struktur Phase 714 pada offset +16 (extended state) belum dibuktikan terpasang. AP bring-up, per-CPU allocation, context switch GS, SMP, dan integrasi syscall_entry ke adapter C Phase 718 tetap belum selesai. Pengujian ini bukan pengganti boot QEMU atau uji perangkat.

Jalankan: npm run test:bootstrap-gs-memory-v719
