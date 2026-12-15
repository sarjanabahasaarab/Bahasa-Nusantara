# Phase 522 — Registri Handler Exception ARM64 Immutable

## Masalah
Dispatcher exception ARM64 sebelumnya menyimpan handler dan konteks pada dua
variabel global biasa. Registrasi ulang dapat menimpa keduanya sementara CPU
lain mungkin sedang membaca pasangan tersebut.

## Perubahan
- Registrasi handler dibuat satu kali; handler null dan registrasi berikutnya ditolak.
- State registrasi memakai publikasi C11 atomic dengan urutan release/acquire.
- Dispatch hanya membaca pasangan handler/konteks setelah state READY.
- Handler dan konteks tidak dapat diganti atau direklamasi melalui API ini.
- Regresi native menjalankan dua registrasi serentak dan memastikan tepat satu
  pemenang serta pasangan konteks tetap konsisten.

## Batas klaim
Perubahan ini mengamankan publikasi registri exception global immutable. Ini
tidak membuktikan SMP ARM64 end-to-end, tidak membuat exception context per-CPU,
dan tidak membuktikan IPI atau scheduler multi-CPU. Registrasi tetap dilakukan
oleh CPU primer pada setup terserialisasi sebelum exception diaktifkan atau CPU
sekunder dibawa online. Konteks callback harus tetap hidup dan aman dipakai
serentak oleh CPU yang dispatch.

Penggunaan syscall service per-CPU/domain tetap mengikuti kontrak pada
user-syscall.h; helper kompatibilitas global bukan pengganti bukti SMP.
