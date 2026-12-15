# Phase 523 — Concurrent ARM64 per-CPU syscall dispatch

## Tujuan

Menambahkan bukti host-native bahwa dua execution thread yang mewakili dua
processing element dapat menjalankan SVC dispatch secara bersamaan dan tetap
menggunakan syscall service milik CPU masing-masing.

## Cakupan uji

- Menyiapkan dua objek per-CPU, dua exception router, dan dua syscall service
  yang berbeda.
- Mengaktifkan satu trampoline exception global yang memilih router melalui
  accessor per-CPU.
- Menjalankan dua worker pthread secara bersamaan.
- Setiap worker mengulang syscall WRITE dan GETPID sebanyak 10.000 kali.
- Memastikan nilai balik WRITE/GETPID dan penghitung callback tetap terikat
  pada konteks CPU yang benar.

## Batas klaim

Ini adalah uji konkurensi host dengan shim per-CPU thread-local. Uji ini
memvalidasi isolasi konteks dispatcher pada model dua thread, bukan boot
firmware SMP, GIC Redistributor, SGI/IPI, preemption nyata, atau eksekusi
QEMU `-smp 2`. Bukti hardware/virtual-platform end-to-end tetap diperlukan
sebelum menyatakan dukungan SMP siap produksi.

## Cara validasi

Workflow `.github/workflows/phase-523-concurrent-arm64-percpu-syscall.yml`
mengompilasi semua komponen dengan strict C11 warnings-as-errors dan
menjalankan regresi konkurensi.
