# Phase 176 — Dispatcher exception per-CPU ARM64

## Tujuan

Menghubungkan state per-CPU Phase 175 ke jalur dispatch exception, sehingga satu entry point arsitektural dapat memilih router berdasarkan CPU yang sedang berjalan.

## Perubahan

- Menambahkan `nusantara_arm64_exception_router_prepare()` untuk menyiapkan router CPU lokal tanpa mengubah handler global.
- Menambahkan `nusantara_arm64_exception_router_enable_percpu_dispatch()` untuk memasang satu trampoline arsitektural.
- Trampoline membaca CPU aktif melalui `nusantara_arm64_percpu_current()`, mengambil `exception_router` milik CPU tersebut, lalu mengirim frame ke router lokal.
- CPU yang tidak valid/tidak siap atau router yang tidak tersedia ditolak dengan mengembalikan `NULL`; tidak ada fallback ke router CPU lain.
- Mempertahankan `nusantara_arm64_exception_router_init()` untuk kompatibilitas mode single-core lama.

## Urutan inisialisasi

1. Siapkan router untuk setiap CPU dengan `router_prepare`.
2. Siapkan dan bind struktur per-CPU, termasuk pointer router lokal dan stack exception.
3. Tandai CPU siap, lalu pasang pointer CPU aktif pada konteks EL1.
4. Pasang trampoline satu kali dengan `enable_percpu_dispatch`.
5. Aktifkan exception/IRQ hanya setelah seluruh komponen CPU tersebut siap.

## Pengujian

Host test Phase 176 memverifikasi bahwa IRQ pada CPU0 dan CPU1 masuk ke router masing-masing, SVC memakai router CPU aktif, dan state CPU yang rusak gagal tertutup. Workflow juga mengompilasi kode untuk target AArch64.

## Batasan

Ini belum mengaktifkan SMP. Belum ada secondary CPU boot, PSCI, GIC redistributor per-CPU, IPI, sinkronisasi publikasi CPU online, atau bukti eksekusi QEMU multi-core. Pemanggil tetap bertanggung jawab atas urutan startup, masking IRQ, lifetime objek, dan pengaturan TPIDR_EL1 pada setiap CPU.
