# Phase 150 — Normalized ARM64 Memory Map to PMM

## Implementasi
Phase 150 menambahkan `nusantara_arm64_boot_memory_init_from_map`. Fungsi menerima extent RAM dan reservation yang telah dinormalisasi oleh Phase 149, memvalidasi seluruh reservation agar page-aligned dan berada sepenuhnya dalam satu extent RAM, lalu menginisialisasi PMM dan menandai frame reservasi sebelum allocator digunakan.

PMM tetap menjadi otoritas validasi extent RAM: urutan, overlap, alignment, overflow, dan ukuran bitmap. Kesalahan input reservation ditemukan sebelum PMM diinisialisasi. Penyimpanan bitmap tetap disediakan caller; tidak ada heap.

## Pengujian
Workflow khusus mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic`, lalu menguji alur normalisasi → PMM, jumlah frame bebas, alokasi pertama setelah reservasi, penolakan free pada frame reserved, dan penolakan reservation tidak sejajar.

## Batasan
Ini adalah jalur bootstrap API yang dapat dipanggil, belum dipanggil oleh ARM64 `image.S` atau jalur boot produksi. Penemuan DTB, ekstraksi /memory dan /reserved-memory, pemilihan storage bitmap, reservasi otomatis kernel/DTB/bootloader, serta aktivasi PMM saat boot masih belum terintegrasi. Belum ada sertifikasi pada perangkat fisik.
