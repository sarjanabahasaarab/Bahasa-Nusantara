# Phase 223 — ARM64 complete identity manifest

## Tujuan
Menyelesaikan satu penghalang penting sebelum transisi MMU: menggabungkan rentang kernel, stack, DTB, UART, dan page-table pool fisik yang dialokasikan PMM ke satu manifest identity-map yang tervalidasi.

## Perubahan
- API baru `nusantara_arm64_boot_identity_sources_build_complete()`.
- Memakai builder page-table identity-map yang sudah ada; tidak menduplikasi logika PTE.
- Menambahkan rentang page-table pool sebagai Normal-WBWA (AttrIdx 0), dengan alamat virtual sama dengan alamat fisiknya.
- Menolak pool kosong, tidak sejajar halaman, overflow, melampaui batas PA 40-bit, atau overlap dengan kernel/DTB/UART.
- Menyatakan role PAGE_TABLES tercakup dan menghapusnya dari missing mask hanya setelah manifest gabungan berhasil dibangun.
- Workflow C11 ketat dan pengujian kasus berhasil/gagal.

## Urutan pemakaian yang diwajibkan
1. PMM harus sudah siap dan pool halaman tabel harus sudah dialokasikan secara contiguous.
2. Pemanggil memasok alamat fisik dan jumlah halaman yang benar-benar dikembalikan PMM.
3. Builder membuat manifest lengkap.
4. Pemanggil masih harus menerapkan PTE dan menjalankan aktivasi serta exception-transition preflight sebelum transisi arsitektur.

## Batasan
Fase ini tidak mengalokasikan pool, tidak mengubah `boot-main.c`, tidak memasang TTBR0, tidak menulis MAIR/TCR/SCTLR, dan tidak mengaktifkan MMU. Belum ada klaim boot QEMU/ARM64. Resolver alias tulis, reservasi PMM di boot entry, linker/exception-vector handoff, dan validasi QEMU tetap pekerjaan integrasi berikutnya.