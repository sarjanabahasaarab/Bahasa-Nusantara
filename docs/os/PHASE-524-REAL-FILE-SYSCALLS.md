# Fase 524 — Operasi syscall berkas melalui backend tepercaya

## Perubahan
- Menghapus perilaku mock yang selalu mengembalikan FD 3 dan jumlah byte seolah berhasil.
- Menambahkan kontrak `SyscallFileOperations` untuk open/read/write/close.
- FILE_OPEN membaca path melalui copyin terbatas 4096 byte, mewajibkan terminator NUL, UTF-8 valid, path absolut, dan menolak traversal `..`.
- Mode open: 0 baca, 1 tulis, 2 baca/tulis, 3 append.
- FILE_READ memakai backend lalu copyout; FILE_WRITE memakai copyin; jumlah transfer dibatasi 1 MiB per syscall.
- FILE_CLOSE mengembalikan EBADF untuk descriptor tidak sah.
- FILE_OPEN memeriksa kapabilitas baca/tulis dari konteks proses.
- Backend yang tidak dipasang mengembalikan ENOSYS; tidak ada sukses palsu.

## Integrasi wajib
Composition root kernel harus memasang `fileOperations` yang terikat pada PID + generasi proses dan meneruskan ke `CapabilityAwareVfs`. Backend wajib menegakkan kepemilikan FD dan izin per resource pada setiap operasi; jangan memasang backend global yang menerima FD tanpa konteks proses.

## Batasan
Fase ini menyediakan syscall runtime dan kontrak backend. Ia belum membuktikan adanya VFS kernel Ring 0 atau syscall hardware pada perangkat fisik. Uji menggunakan backend terkontrol untuk memverifikasi alur copyin/copyout dan hasil syscall.
