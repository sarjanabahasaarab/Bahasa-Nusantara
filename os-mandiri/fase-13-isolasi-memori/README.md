# Phase 13 — Manajemen Ruang Alamat dan Isolasi Memori

## Fitur
- Membuat ruang alamat terpisah berdasarkan PID proses Phase 12.
- Pemetaan virtual dengan alokasi halaman fisik melalui allocator Phase 5.
- Izin baca, tulis, dan eksekusi.
- Larangan pemetaan W+X.
- Validasi alignment halaman dan tumpang tindih alamat virtual.
- Pemeriksaan akses per proses dan penolakan akses lintas proses.
- Perlindungan pemetaan kernel dari mode pengguna.
- Perubahan izin, pelepasan pemetaan, statistik, verifikasi, dan pencatatan log.
- Mendukung metadata arsitektur x86_64 dan aarch64.

## Menjalankan
Memerlukan Node.js 22 atau lebih baru.

```sh
node os-mandiri/fase-13-isolasi-memori/src/utama.js
node --test os-mandiri/fase-13-isolasi-memori/test/isolasi.test.js
```

## Batas implementasi
Ini adalah validator dan simulasi isolasi di ruang pengguna. Belum ada page table aktif, MMU/TLB, CR3/TTBR, fault handler, copy-on-write, swapping, shared memory lintas proses, maupun proteksi DMA. Pemeriksaan akses tidak memindahkan data proses secara nyata.
