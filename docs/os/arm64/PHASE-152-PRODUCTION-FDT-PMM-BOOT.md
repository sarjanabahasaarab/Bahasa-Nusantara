# Phase 152 — Integrasi FDT ke PMM pada Jalur Boot ARM64

## Tujuan
Menghubungkan helper Phase 151 ke entry kernel ARM64 yang benar-benar dijalankan QEMU.

## Alur boot
1. Entry menerima alamat DTB dari firmware/bootloader melalui register x0 sesuai kontrak AArch64 Image.
2. Kernel berpindah ke EL1 bila dimulai dari EL2, menyiapkan stack, lalu mengosongkan BSS.
3. Fungsi nusantara_arm64_boot_main memvalidasi ukuran DTB, menambahkan reservasi image kernel dan DTB, lalu menjalankan parser FDT, normalisasi peta memori, dan bootstrap PMM.
4. Bitmap PMM dan workspace berada dalam BSS kernel; seluruh image kernel masuk reservasi.
5. Kernel memeriksa jumlah frame, lalu melakukan smoke test alokasi dan pembebasan satu frame.
6. NUSANTARA_ARM64_PMM_READY hanya dicetak setelah PMM hidup dan smoke test lulus. Setelah itu entry mencetak NUSANTARA_ARM64_BOOT_OK.

## Batasan
- Bitmap statis 64 KiB membatasi RAM terkelola hingga 1 GiB. Jika kapasitas tidak cukup, boot gagal secara eksplisit.
- DTB dibatasi 2 MiB dan harus dapat dibaca sebelum MMU diaktifkan.
- Bootloader harus mengikuti kontrak AArch64 Image dengan alamat DTB pada x0.
- QEMU virt membuktikan jalur virtual, bukan sertifikasi perangkat ARM64 fisik.
- Fase ini membuktikan bootstrap PMM saat boot; belum mengaktifkan allocator untuk semua subsistem kernel.
