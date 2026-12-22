# Fase 526 — Backend syscall terikat pada generasi proses

## Tujuan
Mencegah konteks syscall lama memperoleh akses kembali ketika nomor PID digunakan ulang oleh proses baru.

## Implementasi
- `CapabilityAwareVfs.asSyscallFileOperations(pid, generation)` membuat backend yang mengunci identitas proses saat backend dibuat.
- Setiap operasi `open/read/write/close` memeriksa bahwa PID scheduler masih sama dan generasi proses yang dikunci masih aktif.
- Provider tepercaya mengambil generasi aktif dari `ProcessManager` saat membangun konteks syscall.
- Backend dari konteks generasi lama tetap ditolak meskipun proses baru menggunakan kembali PID dan nomor descriptor yang sama.

## Pengujian
`pengujian/os/uji_syscall_context_vfs_injection_v1.ts` mencakup simulasi PID reuse, pemeriksaan konteks lama, dan pembacaan melalui konteks generasi baru.

## Batasan
Ini penguatan runtime TypeScript dan simulasi siklus PID. Ini bukan bukti proteksi Ring 0, hardware syscall, atau scheduler multiprosesor native. Pengujian CI harus berhasil sebelum fase dinyatakan lulus.
