# Phase 171 — API Persiapan Subsistem untuk Dispatcher ARM64

Status: implementasi awal; menunggu CI dan tinjauan.  
Tujuan: memisahkan konfigurasi subsistem IRQ/syscall dari kepemilikan dispatcher exception arsitektural.

## Perubahan

- `nusantara_arm64_irq_scheduler_prepare()` menghubungkan callback scheduler ke IRQ runtime tanpa memasang handler exception global.
- `nusantara_arm64_user_syscall_prepare()` memvalidasi dan menyiapkan operasi syscall tanpa mengganti handler exception global.
- `nusantara_arm64_user_syscall_context()` menyediakan alamat konteks stabil yang dimiliki modul syscall untuk diserahkan ke router.
- Fungsi lama `nusantara_arm64_irq_scheduler_init()` dan `nusantara_arm64_user_syscall_init()` tetap dipertahankan sebagai adaptor kompatibilitas yang juga memasang handler global.

## Integrasi QEMU

Fixture Phase 108 sekarang menyiapkan layanan syscall terlebih dahulu, kemudian memasang router sebagai satu-satunya handler global. Handler syscall menerima konteks stabil dari modul syscall. Dengan begitu, fixture EL0 tidak lagi memasang syscall handler global terlebih dahulu lalu menimpanya dengan router.

## Pengujian regresi

- Phase 104: sentinel handler tetap aktif setelah scheduler `prepare()`; scheduler hanya mengambil alih setelah dipasang secara eksplisit.
- Phase 106: sentinel handler tetap aktif setelah syscall `prepare()`; konteks stabil digunakan saat handler dipasang.
- Phase 108: jalur QEMU EL0 menggunakan pola prepare → router.

## Batasan

Ini adalah tahap migrasi single-core. Belum ada state per-CPU, startup CPU sekunder, sinkronisasi publikasi handler, atau klaim SMP. API prepare syscall saat ini mengelola satu konfigurasi aktif global; desain multi-CPU harus memindahkan operasi syscall ke konteks per-CPU/per-kernel sebelum SMP.
