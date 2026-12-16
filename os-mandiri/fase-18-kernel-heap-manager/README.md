# Phase 18 — Kernel Heap Manager

Pengelola heap dinamis untuk kebutuhan kernel yang dibangun di atas allocator halaman Fase 5 dan lapisan keamanan Fase 17.

## Kemampuan
- Alokasi ukuran byte dengan alignment 16 byte.
- Arena heap berbasis halaman fisik; arena dipisah menurut pemilik, kelas kernel/pengguna, dan izin.
- First-fit, pemisahan blok saat alokasi, penggabungan blok bebas saat pelepasan.
- Arena dikembalikan ke allocator halaman ketika seluruh blok di dalamnya sudah bebas.
- Handle dengan generasi, pemeriksaan pemilik, deteksi double-free dan use-after-free.
- Akses memori diteruskan ke pemeriksaan keamanan Fase 17.
- Statistik, inspeksi peta blok, audit, dan verifikasi konsistensi.

## Uji
```sh
node --test os-mandiri/fase-18-kernel-heap-manager/test/kernel-heap.test.js
node os-mandiri/fase-18-kernel-heap-manager/src/utama.js
```

## Batas implementasi
Heap ini masih pengelola metadata perangkat lunak. Alamat fisik adalah alamat hasil model allocator; tidak ada pointer native yang menunjuk RAM, penulisan byte aktual, slab allocator, buddy allocator, guard page MMU, interrupt safety, atau sinkronisasi SMP.
