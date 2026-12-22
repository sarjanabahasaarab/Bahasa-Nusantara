# Fase 524 — Operasi syscall berkas melalui backend tepercaya

## Perubahan
- Menghapus perilaku mock yang selalu mengembalikan FD 3 dan jumlah byte seolah berhasil.
- Menambahkan kontrak `SyscallFileOperations` untuk open/read/write/close.
- FILE_OPEN membaca path melalui copyin byte-per-byte hingga NUL dengan batas 4096 byte, mewajibkan terminator NUL, UTF-8 valid, path absolut, dan menolak traversal `..`.
- Mode open: 0 baca, 1 tulis, 2 baca/tulis, 3 append.
- FILE_READ memakai backend lalu copyout; FILE_WRITE memakai copyin; jumlah transfer dibatasi 1 MiB per syscall.
- FILE_CLOSE mengembalikan EBADF untuk descriptor tidak sah.
- Backend `CapabilityAwareVfs` memeriksa kapabilitas per path saat open/read/write/close; dispatcher tidak memakai pemeriksaan root yang dapat menolak grant terbatas.
- Backend yang tidak dipasang mengembalikan ENOSYS; tidak ada sukses palsu.

## Integrasi wajib
Composition root kernel memasang `fileOperations` dari `CapabilityAwareVfs.asSyscallFileOperations()`. Adapter membaca PID dari provider scheduler tepercaya, menyimpan generasi pada setiap descriptor, memeriksa grant per path, dan membersihkan FD saat proses keluar. Jangan memasang backend global yang menerima FD tanpa konteks proses.

## Batasan
Fase ini menyediakan syscall runtime dan kontrak backend. Ia belum membuktikan adanya VFS kernel Ring 0 atau syscall hardware pada perangkat fisik. Uji mencakup backend terkontrol serta integrasi `CapabilityAwareVfs` dengan proses, grant per path, dan pencabutan descriptor saat terminasi.
