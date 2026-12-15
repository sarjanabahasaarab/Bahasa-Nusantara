# Phase 12 — Manajemen Proses

## Fitur
- PID, nama, status, kode keluar, dan waktu proses.
- Hubungan proses induk dan anak.
- Siklus hidup aktif, ditangguhkan, dan dihentikan.
- Banyak thread per proses melalui pengelola Phase 11.
- Ruang alamat per proses dan metadata pemetaan virtual/fisik.
- Alokasi halaman proses dan stack thread melalui allocator Phase 5.
- Validasi alignment, overlap, dan larangan pemetaan W+X.
- Penghentian rekursif proses anak, pembersihan stack, dan pelepasan halaman.
- Integrasi CPU Phase 4, logger Phase 8, scheduler Phase 10, dan thread Phase 11.

## Menjalankan
Memerlukan Node.js 22 atau lebih baru.

```sh
node os-mandiri/fase-12-manajemen-proses/src/utama.js
node --test os-mandiri/fase-12-manajemen-proses/test/proses.test.js
```

## Batas implementasi
PID dan ruang alamat merupakan model di ruang pengguna. Alokasi halaman menggunakan allocator simulasi Phase 5. Pemetaan virtual/fisik belum dipasang ke page table atau MMU. Belum ada syscall, ELF loader, isolasi privilege hardware, IPC lintas proses, atau pergantian konteks proses pada CPU nyata.
