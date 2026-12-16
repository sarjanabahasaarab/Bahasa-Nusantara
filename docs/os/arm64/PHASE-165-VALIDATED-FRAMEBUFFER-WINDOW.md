# Phase 165 — Pengikatan Jendela Framebuffer ke Layout VA Tervalidasi

## Perubahan
Modul `framebuffer-window-layout-bind` menginisialisasi allocator VA framebuffer hanya dari wilayah `FRAMEBUFFER_WINDOW` pada `kernel-va-layout` yang telah tervalidasi. Pemanggil tetap menyediakan metadata entry dan kapasitasnya.

## Jaminan
- Layout null/tidak valid ditolak sebelum allocator disentuh.
- Base dan panjang tidak disalin dari input bebas; keduanya diperoleh melalui getter layout tervalidasi.
- Validasi alignment, batas VA, panjang, dan kapasitas tetap dilakukan oleh allocator Phase 160.
- Uji integrasi mengalokasikan serta melepas lease dan menguji penolakan layout overlap.

## Batasan
Belum mengubah `boot-main`, belum memilih alamat virtual produksi, belum menghubungkan konfigurasi linker/page-table root, dan belum memasang PTE atau mengaktifkan MMU. Pengujian kontrak C11 bukan bukti framebuffer tampil pada perangkat.
