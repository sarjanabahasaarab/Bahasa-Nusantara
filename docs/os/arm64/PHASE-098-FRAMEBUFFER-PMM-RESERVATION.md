# Phase 98 — Reservasi fisik framebuffer pada bootstrap PMM ARM64

## Perubahan
- Memperbaiki descriptor ARM64: halaman kernel non-eksekusi kini menetapkan PXN dan UXN. Sebelumnya hanya UXN yang ditetapkan; pengujian Phase 97 menangkap kekurangan tersebut.
- Menambahkan helper untuk mengubah alamat dan panjang framebuffer menjadi rentang reservasi fisik yang dibulatkan ke batas halaman 4 KiB (atau ukuran halaman pangkat dua lain).
- Helper menolak panjang nol, ukuran halaman tidak valid, overflow alamat, dan hasil rentang yang tidak valid; output dibersihkan saat gagal.

## Integrasi dengan PMM
Hasil helper harus ditambahkan ke daftar `extra_reservations` sebelum memanggil `nusantara_arm64_fdt_pmm_bootstrap`. Bootstrap FDT yang sudah ada akan menggabungkan dan menormalkan reservasi itu, lalu PMM menandai frame terkait sebagai reserved. Rentang framebuffer yang berada di luar RAM tidak akan menjadi frame yang dapat dialokasikan.

## Batasan
- Ini menyiapkan dan memvalidasi reservasi; belum membaca framebuffer dari node FDT / Multiboot2 secara otomatis, dan belum memasang virtual mapping framebuffer ke boot path produksi.
- Pemanggil tetap wajib memasukkan alamat framebuffer tepercaya dari firmware/bootloader dan meneruskan hasil reservasi ke bootstrap.
- Tidak mengaktifkan output layar atau membuktikan tampilan pada perangkat nyata.
