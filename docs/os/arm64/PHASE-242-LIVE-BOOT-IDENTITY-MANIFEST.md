# Phase 242 — Manifest Identitas Boot ARM64

Status: **validasi sumber boot aktif; manifest pemetaan MMU masih belum lengkap**.

## Perubahan dan koreksi keselamatan

Kernel ARM64 membangun manifest sumber dari alamat boot aktual:

- image kernel dari simbol linker `_image_start` sampai `_image_end`;
- stack aktif dari `arm64_stack_bottom` sampai `arm64_stack_top`;
- DTB dari alamat yang diberikan firmware/QEMU;
- UART virt pada alamat MMIO platform.

Audit lanjutan menemukan bahwa stack dan workspace BSS memang berada di dalam rentang image, tetapi hal itu **tidak membuktikan adanya pemetaan terpisah dengan izin yang benar**. Pemeriksaan exception membutuhkan role STACK tersendiri dan stack harus non-executable. Memetakan seluruh image sebagai executable berisiko membuat data/stack ikut executable (pelanggaran W^X).

Karena itu implementasi kini hanya menandai kernel image, DTB, dan UART sebagai role yang benar-benar memiliki rentang pemetaan eksplisit. Role stack, page-table pool, metadata PMM, dan workspace FDT tetap tercatat sebagai belum terpenuhi. Penambahan page-table pool saja juga belum cukup untuk menyatakan manifest lengkap.

Kernel mencetak:

- `NUSANTARA_ARM64_IDENTITY_SOURCES_VALID` setelah rentang sumber tervalidasi;
- `NUSANTARA_ARM64_REQUIRED_MAPPINGS_PENDING` untuk menegaskan bahwa role pemetaan penting masih belum lengkap.

Workflow QEMU memeriksa kedua penanda tersebut. Penanda ini bukan klaim bahwa MMU aktif atau desktop sudah tampil.

## Yang belum dilakukan

- Belum ada pemisahan linker untuk text/rodata/data/BSS/stack dengan permission W^X.
- Belum ada mapping role stack, PMM metadata, FDT workspace, exception vector, dan transition trampoline yang lengkap.
- Belum ada page-table pool PMM aktif dengan alias tulis yang tervalidasi.
- Belum ada penerapan manifest ke PTE, pemasangan TTBR0, atau aktivasi MMU.
- Framebuffer belum dipetakan dan renderer splash/desktop belum dipanggil dari jalur boot aktif.

MMU tidak boleh diaktifkan sampai seluruh rentang yang dipakai saat transisi terpetakan, izin executable/non-executable benar, dan preflight memori serta exception menyatakan READY.

## Bukti

Uji kontrak Fase 168 dan 223 diperbarui agar menolak klaim bahwa stack/BSS otomatis sudah memiliki role pemetaan aman. Hasil QEMU terbaru tetap harus dibaca dari GitHub Actions; perubahan kode dan kontrak uji saja bukan bukti boot berhasil.
