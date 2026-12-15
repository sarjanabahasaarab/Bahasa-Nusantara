# Phase 171 — Manifest Identity Mapping untuk Page-Table Storage

## Implementasi

Phase 171 menambahkan helper untuk memasukkan rentang pool page table yang
dialokasikan PMM ke manifest identity mapping ARM64. Rentang dihitung dari
physical base dan jumlah halaman 4 KiB, lalu ditambahkan sebagai role
`PAGE_TABLES`, dengan VA=PA dan MAIR AttrIdx 0 (Normal-WBWA).

Helper menggunakan validator manifest Phase 167 untuk memeriksa batas PA 40-bit,
VA 48-bit, alignment, role ganda, dan overlap dengan kernel/stack/UART atau
rentang lain. Output dikosongkan jika validasi gagal.

## API

`nusantara_arm64_boot_page_table_identity_plan_build()`

## Validasi

Workflow strict C11 menguji manifest valid, pemetaan identity, atribut normal
memory, tabrakan dengan kernel image, overflow batas fisik, dan input kosong.

## Batasan keselamatan

Ini baru membangun manifest; belum menulis PTE ke MMU, belum menghubungkan
manifest dengan pool PMM di boot-main, belum memetakan semua RAM/DTB/PMM metadata
dan belum memanggil `nusantara_arm64_mmu_enable_el1()`. Aktivasi MMU tidak boleh
dilakukan sampai seluruh instruksi, stack, vector table, data yang sedang
digunakan, page-table storage, dan MMIO yang diperlukan telah dipetakan dengan
atribut yang sesuai. Karena itu Phase 171 tidak mengaktifkan MMU.
