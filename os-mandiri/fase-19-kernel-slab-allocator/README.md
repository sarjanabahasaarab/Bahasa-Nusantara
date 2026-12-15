# Phase 19 — Kernel Slab Allocator

Allocator objek kecil berbasis cache yang dibangun di atas Kernel Heap Manager Fase 18.

## Kemampuan
- Cache ukuran 16, 32, 64, 128, 256, 512, 1024, dan 2048 byte.
- Memilih cache terkecil yang dapat menampung objek.
- Slab dibagi menjadi slot berukuran tetap.
- Penggunaan ulang slot kosong selama slab masih memiliki objek aktif.
- Status slab KOSONG, SEBAGIAN, dan PENUH.
- Pemisahan slab berdasarkan pemilik, kelas, dan izin.
- Pemeriksaan handle, generasi, pemilik, batas akses, double-free, dan use-after-free.
- Mengembalikan slab ke heap ketika seluruh slot telah kosong.
- Statistik, inspeksi slot, audit, dan verifikasi struktur.

## Uji
```sh
node --test os-mandiri/fase-19-kernel-slab-allocator/test/slab-allocator.test.js
node os-mandiri/fase-19-kernel-slab-allocator/src/utama.js
```

## Batas implementasi
Implementasi ini adalah model metadata perangkat lunak di atas Phase 18. Belum ada pointer native atau byte RAM aktual, locking SMP, per-CPU cache, interrupt-safe allocator, constructor/destructor objek native, atau sanitasi byte memori.
