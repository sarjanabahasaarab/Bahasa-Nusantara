# Phase 99 — Handoff reservasi framebuffer ke PMM

## Perubahan
- Menambahkan `nusantara_arm64_framebuffer_reservation_append` untuk mengubah rentang byte framebuffer menjadi rentang berbatas halaman, lalu menambahkannya ke array `extra_reservations` milik pemanggil.
- Penambahan bersifat atomik: jika alamat, panjang, ukuran halaman, pointer, atau kapasitas tidak valid, array dan penghitung tidak berubah.
- Array hasil dapat diteruskan langsung sebagai `extra_reservations` ke `nusantara_arm64_fdt_pmm_bootstrap`.
- Pengujian mencakup rentang tak sejajar, penambahan beberapa rentang, kapasitas penuh, input nol, dan pointer penghitung null.

## Kontrak keselamatan
- Bootstrap PMM tetap memvalidasi bahwa setiap extra reservation berada sepenuhnya di dalam rentang RAM. Rentang MMIO/framebuffer di luar RAM ditolak; jangan memaksakannya sebagai RAM.
- Pemanggil wajib hanya memasukkan alamat framebuffer dari sumber firmware/bootloader yang telah divalidasi.
- API ini mempermudah handoff, tetapi belum secara otomatis menemukan node `simple-framebuffer` dari FDT dan belum otomatis memanggil bootstrap produksi.

## Batasan yang belum selesai
Belum ada pemetaan virtual framebuffer pada boot ARM64 produksi maupun bukti output visual perangkat nyata. Tahap berikutnya adalah parser node FDT `simple-framebuffer`, validasi format/dimensi/stride, dan adapter yang menggabungkan hasilnya ke bootstrap hanya jika seluruh rentang benar-benar RAM-backed.
