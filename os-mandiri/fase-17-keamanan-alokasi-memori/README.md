# Phase 17 — Keamanan Alokasi Memori dan Perlindungan Kernel

Phase ini menambahkan lapisan keamanan di atas allocator Fase 5. Pengelola baru melacak kepemilikan blok, generasi handle, izin, kuota, status hidup/mati, canary metadata, audit, dan kebocoran alokasi.

## Fitur
- Deteksi dan penolakan double-free serta use-after-free.
- Pemeriksaan pemilik dan generasi handle untuk menghindari pelepasan/akses blok yang salah.
- Perlindungan alokasi kernel dari mode pengguna.
- Validasi izin baca/tulis/eksekusi dan larangan W+X.
- Kuota halaman per pemilik.
- Metadata canary, inspeksi blok aktif, laporan alokasi yang belum dilepas, dan audit terbatas.
- Integrasi langsung dengan allocator Phase 5 melalui antarmuka `alokasikan` dan `lepaskan`.

## Menjalankan
Memerlukan Node.js 22 atau lebih baru.

```sh
node os-mandiri/fase-17-keamanan-alokasi-memori/src/utama.js
node --test os-mandiri/fase-17-keamanan-alokasi-memori/test/memory-guard.test.js
```

## Batas implementasi
Ini masih pengamanan allocator berbasis metadata perangkat lunak. Canary belum ditempatkan pada red-zone RAM, poisoning tidak menimpa byte memori, dan belum ada KASAN, guard page hardware, memory tagging, MMU aktif, atau proteksi DMA. Laporan kebocoran hanya mencakup blok yang dikelola wrapper ini.
