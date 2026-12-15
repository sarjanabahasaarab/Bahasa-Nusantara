# Fase 16 — Perlindungan Memori dan Pengendalian Akses

Fase ini menambahkan satu titik pemeriksaan kebijakan akses di atas isolasi Fase 13, VMM Fase 14, dan demand paging Fase 15.

## Kemampuan
- Memvalidasi identitas proses peminta dan target serta status aktifnya.
- Memeriksa izin baca, tulis, dan eksekusi sebelum akses diteruskan.
- Menolak akses lintas proses dan akses pengguna ke wilayah kernel.
- Memastikan alamat berada di wilayah virtual yang terdaftar.
- Meneruskan akses yang lolos kebijakan ke demand paging/VMM.
- Mencatat keputusan akses yang diizinkan maupun ditolak.
- Menyediakan audit terbatas kapasitas, statistik, dan pemeriksaan konsistensi.
- Mendukung model proses x86_64 dan AArch64.

## Menjalankan
Memerlukan Node.js 22 atau lebih baru.

```sh
node os-mandiri/fase-16-perlindungan-memori/src/utama.js
node --test os-mandiri/fase-16-perlindungan-memori/test/access-control.test.js
```

## Batas implementasi
Ini adalah pengendalian kebijakan pada model perangkat lunak, bukan proteksi CPU aktif. Audit belum persisten atau tahan manipulasi kernel. Akses lintas proses tetap ditolak; shared memory/capability belum tersedia. Belum ada privilege ring, syscall boundary, MMU aktif, SMEP/SMAP, PAN, maupun proteksi DMA perangkat keras.
