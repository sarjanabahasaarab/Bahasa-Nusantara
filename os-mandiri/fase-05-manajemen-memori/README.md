# Fase 5 — Fondasi Manajemen Memori Fisik dan Virtual

Fase ini memperkenalkan model peta memori, pengelolaan bingkai halaman fisik 4 KiB, alokasi/pelepasan halaman, dan pemeriksaan pemetaan alamat virtual.

## Isi
- konfigurasi/memori.json: kebijakan dasar memori.
- src/memori.js: validator peta, allocator bingkai, dan validator pemetaan virtual.
- src/utama.js: pemeriksaan contoh.
- test/memori.test.js: 20 pengujian otomatis.

## Menjalankan
Memerlukan Node.js 20 atau lebih baru.

    node os-mandiri/fase-05-manajemen-memori/src/utama.js
    node --test os-mandiri/fase-05-manajemen-memori/test/memori.test.js

## Batas implementasi
Status fase ini adalah simulasi dan validator di ruang pengguna. Allocator mengelola model daftar halaman, bukan RAM fisik secara langsung. Belum ada pembacaan firmware memory map, allocator bitmap kernel, page-table x86_64/ARM, TLB invalidation, proteksi MMU, atau pengujian boot perangkat keras. Implementasi tersebut menjadi pekerjaan fase kernel lanjutan.
