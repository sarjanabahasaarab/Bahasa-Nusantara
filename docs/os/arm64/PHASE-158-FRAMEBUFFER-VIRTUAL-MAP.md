# Phase 158 — Pemetaan virtual framebuffer ARM64

## Tujuan
Menyediakan adapter pemetaan seluruh rentang framebuffer dari alamat fisik FDT ke jendela alamat virtual kernel.

## Implementasi
- `framebuffer-map.h/.c` menyediakan `nusantara_arm64_framebuffer_map_range()`.
- Rentang fisik dibulatkan ke halaman 4 KiB melalui validator/reservation yang sama dengan PMM.
- Alamat virtual harus page-aligned, rentang VA dan PA harus berada di bawah batas 48-bit, dan overflow ditolak.
- Setiap halaman dipetakan memakai `nusantara_arm64_mmu_map_framebuffer_page()`: AttrIdx 2 (Normal Non-cacheable), kernel RW, PXN dan UXN.
- Hasil menyimpan alamat virtual dasar, alamat virtual piksel pertama (mempertahankan offset fisik), panjang, dan jumlah halaman.
- Seluruh VA diperiksa lebih dulu agar mapping yang sudah ada tidak tertimpa.

## Batasan dan keselamatan
- Tidak mengaktifkan MMU atau memasang TTBR0; pemanggil bertanggung jawab atas root/table allocator, konfigurasi MAIR/TCR, instalasi tabel, serta reservasi VA.
- Tidak boleh ada alias cacheable untuk halaman PA yang sama.
- Jika allocator tabel gagal di tengah proses, PTE sebelumnya tidak dapat dibatalkan oleh API ini. `mapped_pages` melaporkan progres; pemanggil wajib membuang/membangun ulang tabel sebelum mencoba ulang.
- Belum dihubungkan ke jalur boot dan belum menghasilkan gambar di layar. Ini fondasi pemetaan dan kontrak uji, bukan bukti display aktif.
