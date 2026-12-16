# Fase 14 — Virtual Memory Manager (VMM)

Fase ini membangun struktur tabel halaman virtual empat tingkat untuk x86_64 dan AArch64, dengan ukuran halaman 4 KiB dan 512 entri per tingkat.

## Fitur
- Menghubungkan ruang alamat dan pemetaan dari Fase 13.
- Pohon tabel halaman jarang empat tingkat (PML4/PDPT/PD/PT sebagai model indeks).
- Perhitungan indeks halaman 9-bit dan offset 12-bit.
- Validasi alamat kanonis 48-bit bagian bawah.
- Penerjemahan alamat virtual ke alamat fisik beserta offset.
- Pemeriksaan izin baca, tulis, eksekusi, dan perlindungan pemetaan kernel.
- Cache TLB simulasi per PID, statistik hit/miss, dan invalidasi saat tabel berubah.
- Sinkronisasi, penghapusan pemetaan, statistik, dan verifikasi konsistensi.

## Menjalankan

Memerlukan Node.js 22 atau lebih baru.

```sh
node os-mandiri/fase-14-virtual-memory-manager/src/utama.js
node --test os-mandiri/fase-14-virtual-memory-manager/test/vmm.test.js
```

## Batas implementasi

Seluruh struktur tabel halaman dan TLB masih berupa struktur perangkat lunak. Belum ada alokasi halaman fisik untuk node tabel, aktivasi MMU, pemuatan CR3/TTBR, TLB CPU, page-fault handler, huge page, LA57, atau dukungan granule ARM selain model 4 KiB. Alamat virtual dibatasi ke 48-bit kanonis bagian bawah. Ini belum merupakan pemetaan memori aktif pada perangkat keras.
