# Phase 242 — Manifest Identitas Boot ARM64 yang Dijalankan Kernel

Status: **implementasi awal, validasi QEMU menunggu workflow terbaru**.

## Perubahan

Kernel ARM64 kini membangun manifest identitas dari alamat yang benar-benar tersedia pada jalur boot:

- rentang image kernel dari simbol linker `_image_start` sampai `_image_end`;
- rentang stack aktif dari `arm64_stack_bottom` sampai `arm64_stack_top`;
- alamat dan panjang DTB yang diteruskan firmware/QEMU;
- UART virt pada alamat MMIO yang ditetapkan platform.

Manifest memeriksa alignment halaman, rentang alamat fisik, konflik/overlap, dan cakupan stack di dalam image. Kernel mencetak:

- `NUSANTARA_ARM64_IDENTITY_MANIFEST_READY` jika sumber pemetaan lolos validasi;
- `NUSANTARA_ARM64_PAGE_TABLE_POOL_PENDING` untuk menandai bahwa alokasi page-table pool nyata belum dilakukan.

Workflow QEMU kini mewajibkan kedua penanda tersebut selain sentinel boot. Ini memastikan manifest benar-benar dipanggil oleh `boot-main.c`, bukan hanya dikompilasi sebagai pustaka yang tidak digunakan.

## Batasan yang belum selesai

Fase ini **tidak mengaktifkan MMU**. Belum ada page-table pool yang dialokasikan dari PMM, belum ada pemetaan identitas yang diterapkan ke tabel halaman kernel, dan belum ada pemanggilan `nusantara_arm64_mmu_enable_el1()`. Framebuffer juga belum dipetakan atau dirender ke layar.

Aktivasi MMU tetap menunggu resolver alias tulis page-table pool, pemetaan seluruh rentang RAM yang masih dipakai, validasi vektor/exception, serta pemeriksaan transisi sebelum register sistem diubah.

## Bukti pengujian

Workflow `.github/workflows/arm64-qemu-boot-phase92.yml` membangun Image ARM64, menjalankannya di QEMU virt, dan memeriksa sentinel boot serta dua penanda manifest. Status akhir harus dibaca dari hasil GitHub Actions; perubahan kode saja bukan bukti kelulusan.
