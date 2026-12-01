# Phase 155 — Klasifikasi framebuffer untuk PMM

## Tujuan
Menghubungkan descriptor framebuffer hasil parser FDT dengan kebijakan reservasi PMM tanpa memperlakukan alamat MMIO sebagai RAM.

## Perilaku
- Rentang framebuffer divalidasi dan dibulatkan ke batas halaman melalui validator Phase 153.
- Jika seluruh rentang halaman berada di dalam tepat satu extent RAM, extent ditambahkan ke `extra_reservations` untuk diberikan kepada `nusantara_arm64_fdt_pmm_bootstrap`.
- Jika rentang sepenuhnya berada di luar semua extent RAM, hasilnya `DEVICE_MEMORY`; tidak ada alamat yang ditambahkan ke PMM.
- Jika rentang memotong batas RAM, melewati lebih dari satu extent, atau data extent tidak valid, fungsi gagal dengan aman.
- Jalur gagal tidak mengubah array, penghitung, maupun keluaran klasifikasi.

## Batasan
Ini adalah adapter kontrak memori, bukan aktivasi display. Pemanggil masih harus menjalankan ekstraksi FDT, memanggil adapter ini, lalu meneruskan reservasi RAM-backed ke bootstrap PMM. Pemetaan virtual framebuffer, atribut MMU device-memory, akses framebuffer, dan pengujian perangkat fisik belum dilakukan oleh fase ini.
