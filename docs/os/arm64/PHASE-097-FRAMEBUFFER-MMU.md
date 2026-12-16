# Phase 97 — Pemetaan halaman framebuffer ARM64

## Tujuan
Menyediakan primitive tabel halaman ARM64 untuk memetakan satu halaman fisik framebuffer sebagai memori Normal Non-cacheable, hanya dapat ditulis kernel dan tidak dapat dieksekusi.

## Implementasi
- MAIR AttrIdx 2 ditetapkan ke atribut Normal Non-cacheable (0x44).
- `nusantara_arm64_mmu_map_framebuffer_page` memetakan satu halaman 4 KiB dengan AttrIdx 2, kernel RW, PXN dan UXN.
- Pemetaan biasa tetap menggunakan AttrIdx 0 (Normal WBWA).
- Descriptor yang sudah terisi tidak ditimpa; alamat virtual/fisik harus sejajar halaman dan berada dalam batas alamat yang didukung.

## Batasan dan keselamatan
- Pemanggil wajib memastikan tidak ada alias virtual cacheable untuk halaman fisik yang sama.
- API ini hanya membangun descriptor; aktivasi MMU, pemilihan alamat virtual framebuffer, reservasi rentang PMM, sinkronisasi cache/TLB, dan integrasi boot/display tetap menjadi pekerjaan kernel platform.
- Ini bukan implementasi x86-64. Jalur native x86-64 belum memiliki page-table backend C yang sepadan.
- Uji host membuktikan kontrak descriptor; cross-compile membuktikan kode dapat dikompilasi untuk AArch64. QEMU/perangkat nyata tetap diperlukan untuk membuktikan output layar.

## Pengujian
Workflow Phase 97 menjalankan uji host strict C11, regresi MAIR, dan cross-compile AArch64.
