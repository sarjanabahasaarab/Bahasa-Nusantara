# Phase 836 — Atomisitas preflight GS syscall bridge

## Tujuan
Memperkuat regresi adapter syscall C untuk memastikan penolakan preflight alamat user tidak menerbitkan hasil syscall parsial.

## Pemeriksaan
- CPU-local tetap pada fase IDLE.
- Generation CPU-local tidak bertambah ketika `user_rsp` ditolak.
- Sentinel pada `out_result.status` dan `out_result.value` tetap utuh ketika bridge menolak permintaan sebelum dispatch.

## Interpretasi
Bridge saat ini melakukan validasi ABI dan resolusi konteks sebelum memulai transaksi CPU-local. Tes ini mengunci perilaku failure-atomic pada jalur input yang gagal di `nus_x86_64_syscall_cpu_local_begin`.

## Batasan
Tes C host-side tidak membuktikan sinkronisasi SMP, perilaku interrupt/NMI, maupun integrasi dengan instruksi hardware SYSCALL. Pengujian QEMU tetap diperlukan.
