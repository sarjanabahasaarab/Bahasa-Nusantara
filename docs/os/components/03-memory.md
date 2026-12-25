# Komponen 03 — Manajemen memori

## Implementasi native yang tersedia

- `03-memory-range.[ch]`: validasi rentang alamat, containment, dan overlap dengan pemeriksaan overflow.
- `03-physical-frame-allocator.[ch]`: allocator PMM bitmap statis dengan buffer metadata yang disediakan caller.
- `nus_pmm_reserve`: menandai rentang frame firmware/kernel sebagai reserved; operasi idempotent dan menolak konflik dengan frame yang sedang dialokasikan.
- `nus_pmm_alloc`: mencari run frame fisik berurutan, menerapkan alignment terhadap PFN fisik, dan memperbarui cursor pencarian.
- `nus_pmm_free`: memvalidasi seluruh rentang sebelum mengubah bitmap sehingga kegagalan free parsial tidak membebaskan sebagian frame.

Allocator memisahkan bitmap allocated dan reserved. Semua metadata disediakan caller; tidak ada heap allocation tersembunyi. Ini adalah primitive PMM host-testable, belum allocator yang otomatis membaca memory map firmware.

## Pengujian

`pengujian/os/uji_pmm_frame_allocator_native.c` mencakup reservasi idempotent, alokasi contiguous/aligned, pembebasan, double-free, konflik, rentang/buffer invalid, dan atomicity saat free gagal. Runner `pengujian/os/uji_pmm_frame_allocator_native.sh` dikaitkan dengan workflow `.github/workflows/pmm-frame-allocator-native.yml` yang berdiri sendiri agar tidak mengubah runner bersama milik kontribusi lain.

## Batas yang belum selesai

- Belum ada ingestion memory map UEFI/Multiboot2 dan normalisasi reserved regions otomatis.
- Belum ada integrasi allocator ke kernel boot path atau allocator page-table.
- Belum ada VMM/page-table mapping, guard page, reclaim, NUMA, DMA zone, atau OOM policy.
- Belum ada stress test SMP/lock contention; primitive ini belum thread-safe dan caller wajib melakukan serialisasi.
- Bitmap buffers harus terpisah dan tidak overlap; allocator tidak dapat membuktikan validitas alamat buffer yang diberikan caller.

## Kriteria penerimaan PMM penuh

Firmware memory map diparse dan dinormalisasi; reserved/kernel/module ranges dikecualikan; allocator terhubung ke page allocator dan VMM; concurrency dilindungi; dan QEMU stress tests membuktikan tidak ada double allocation/overlap.
