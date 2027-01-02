# Phase 834 — Syscall entry frame buffer overlap hardening

## Tujuan
Mencegah penyalinan frame syscall ke buffer tujuan yang sebagian bertumpang tindih dengan buffer sumber.

## Perubahan
- Menolak overlap parsial sebelum membaca isi frame atau menulis snapshot.
- Memeriksa jarak alamat dengan pengurangan uintptr_t agar pemeriksaan rentang tidak bergantung pada penjumlahan alamat yang dapat meluap.
- Tetap mengizinkan alias tepat (source == snapshot), yang merupakan operasi salin tanpa perubahan.
- Menguji overlap kedua arah dan memastikan byte snapshot tidak berubah saat penolakan.

## Validasi
Workflow Phase 717 mengompilasi helper dan pengujian dengan C11, -Wall, -Wextra, -Werror, dan -pedantic. Hasil CI harus diperiksa setelah PR dibuka.

## Batasan
Pengujian ini mencakup kontrak helper C di host. Ini bukan bukti eksekusi syscall hardware, integrasi assembly, atau transisi privilege.
