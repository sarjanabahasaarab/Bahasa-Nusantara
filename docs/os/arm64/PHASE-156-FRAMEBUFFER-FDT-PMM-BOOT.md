# Phase 156 — Integrasi framebuffer FDT ke PMM pada boot ARM64

## Tujuan
Menyambungkan descriptor `simple-framebuffer` yang ditemukan dari DTB dengan klasifikasi RAM/MMIO Phase 155 sebelum bootstrap PMM produksi.

## Alur
1. Entry ARM64 menerima alamat DTB dari register x0.
2. Kernel memvalidasi ukuran DTB dan menyiapkan reservasi image kernel serta DTB.
3. Ekstraksi FDT membaca extent RAM ke buffer terbatas.
4. Parser Phase 154 mencari satu node `simple-framebuffer` yang valid.
5. Jika descriptor ditemukan, Phase 155 menentukan apakah framebuffer berada di RAM atau sepenuhnya di luar RAM.
6. Framebuffer RAM-backed ditambahkan sebagai reservasi ekstra sebelum PMM bootstrap. Rentang device-memory tidak pernah dimasukkan ke allocator RAM.
7. PMM bootstrap memvalidasi ulang DTB, menormalkan peta, dan menginisialisasi allocator.

## Sentinel UART
- `NUSANTARA_ARM64_FRAMEBUFFER_RAM_RESERVED`
- `NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY`
- `NUSANTARA_ARM64_FRAMEBUFFER_NOT_PRESENT`
- `NUSANTARA_ARM64_PMM_READY`
- `NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_READY` jika descriptor framebuffer tervalidasi dan berhasil dipublikasikan.
- `NUSANTARA_ARM64_DISPLAY_ACTIVATION_PENDING` menegaskan bahwa descriptor sudah tersedia, tetapi pemetaan virtual dan aktivasi layar belum dilakukan.
- `NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_ABSENT` jika tidak ada descriptor framebuffer yang dipublikasikan.

## Batasan yang masih ada
- Parser mengembalikan false untuk kondisi node tidak ditemukan maupun descriptor tidak valid; jalur boot memperlakukan keduanya sebagai framebuffer opsional yang tidak tersedia. Tahap berikutnya perlu status parser tri-state agar kerusakan descriptor dapat dibedakan dari ketiadaan node.
- Fase ini hanya mengamankan kepemilikan memori dan menerbitkan status handoff yang tervalidasi. Belum membuat pemetaan virtual framebuffer, belum mengatur atribut MMU untuk MMIO, dan belum menulis piksel atau mengaktifkan tampilan. Sentinel `DISPLAY_ACTIVATION_PENDING` bukan bukti tampilan aktif.
- QEMU virt headless umumnya tidak menyediakan node simple-framebuffer; karena itu sentinel NOT_PRESENT adalah hasil yang sah untuk pengujian boot headless.
- Pengujian QEMU tidak menggantikan pengujian perangkat ARM64 fisik.


## Catatan validasi QEMU terbaru

Fixture QEMU harus menempatkan framebuffer RAM pada rentang yang tidak bertumpang tindih dengan area pemuatan DTB. Pada konfigurasi `-m 256M`, alamat `0x48000000` dipakai QEMU untuk DTB; karena itu fixture framebuffer menggunakan `0x4A000000` (rentang 8 MiB) agar pemetaan Normal-NC framebuffer tidak bertabrakan dengan pemetaan Normal-WB DTB. Pemeriksaan overlap kernel tetap dipertahankan sebagai pengaman.
