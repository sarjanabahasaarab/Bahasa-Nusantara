# Fase 525 — Integrasi otomatis backend VFS ke konteks syscall

## Perubahan
- `ProcessManager` menyediakan registrasi provider backend berkas tepercaya.
- `CapabilityAwareVfs` mendaftarkan dirinya sebagai provider dan melepas registrasi saat `dispose()`.
- `createSyscallContext(pid, tid)` memasang `fileOperations` hanya jika PID tersebut sama dengan PID aktif dari provider scheduler.
- Jalur `dispatchSyscallFromActiveThread` yang telah memverifikasi TCB aktif kini menerima backend secara otomatis melalui konteks tepercaya; tidak perlu menyisipkan backend dari pemanggil syscall.
- Adapter tetap mengambil PID aktif dari provider scheduler dan memeriksa descriptor serta generasi proses.

## Pengujian
`pengujian/os/uji_syscall_context_vfs_injection_v1.ts` memeriksa pemasangan otomatis, penolakan injeksi untuk proses nonaktif, isolasi descriptor lintas PID, operasi pemilik, serta pencabutan setelah proses keluar.

## Batasan
Ini integrasi runtime TypeScript. Belum membuktikan syscall Ring 0, transport IPC kernel native, atau VFS fisik pada perangkat. Provider harus didaftarkan oleh composition root tepercaya dan scheduler harus memasok PID aktif yang benar.
