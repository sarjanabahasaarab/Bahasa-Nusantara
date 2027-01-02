# Phase 833 — Syscall entry frame capture failure atomicity

## Tujuan
Memastikan fungsi capture frame entry syscall tidak menulis sebagian output ketika validasi input gagal.

## Cakupan
- Snapshot output diberi nilai sentinel sebelum setiap pemanggilan yang ditolak.
- User RSP di luar rentang, user RIP di luar rentang, source tidak aligned, dan destination tidak aligned harus ditolak.
- Setelah penolakan, seluruh byte output dibandingkan dengan snapshot awal menggunakan `memcmp`.

## Batasan
Pengujian host atas helper C. Ini tidak membuktikan register save/restore pada instruksi `syscall_entry`, pemanggilan adapter C dari assembly, ataupun keamanan transisi SYSRETQ/IRETQ.

## Validasi
Jalankan `pengujian/os/uji_x86_64_syscall_entry_frame_fase717.sh` dengan C11 strict warnings. Status workflow dan hasil lokal tetap harus diverifikasi secara terpisah.
