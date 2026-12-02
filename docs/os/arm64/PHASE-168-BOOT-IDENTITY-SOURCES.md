# Phase 168 — Sumber Nyata Manifest Identity Map ARM64

## Tujuan

Mengubah manifest Phase 167 menjadi daftar rentang yang bersumber dari kontrak boot yang benar-benar ada di repository. Fase ini tetap berupa persiapan dan validasi; belum memasang page table atau mengaktifkan MMU.

## Sumber yang ditemukan

- Kernel image: simbol _image_start dan _image_end dari image.S / image.ld. Image mencakup .text, .rodata, .data, dan .bss.
- Stack aktif: simbol arm64_stack_bottom dan arm64_stack_top dari image.S. Stack 16 KiB ditempatkan di .bss.stack, yang masuk ke rentang image.
- DTB: alamat diterima melalui register x0, diteruskan ke nusantara_arm64_boot_main; panjang dibaca dari header FDT. Rentang dibulatkan ke batas halaman 4 KiB.
- UART: PL011 QEMU virt pada physical base 0x09000000, satu halaman 4 KiB, menggunakan MAIR AttrIdx 1 Device-nGnRE.
- PMM/FDT workspace: array dan allocator statis di boot-main.c berada di BSS kernel. Karena sudah tercakup oleh image mapping, tidak dibuat sebagai mapping terpisah yang tumpang tindih.

## Hasil API

nusantara_arm64_boot_identity_sources_build() membangun tiga rentang mapping identity yang tidak tumpang tindih: kernel image, DTB, dan UART. Stack, metadata PMM, dan workspace FDT dilaporkan sebagai role yang tercakup oleh image/stack.

Role page tables tetap dinyatakan hilang. Repository belum menyediakan sumber rentang fisik untuk root dan seluruh level translation table yang akan aktif. Fase ini tidak mengarang alamatnya dan tidak menganggap manifest siap untuk aktivasi MMU.

## Validasi

Workflow Phase 168 mengompilasi C11 dengan -Wall -Wextra -Werror -pedantic dan menguji:
- sumber image/stack/DTB yang valid;
- pembulatan DTB ke halaman;
- atribut Device untuk UART;
- stack di luar image;
- overflow alamat DTB;
- overlap DTB dengan image;
- argumen null;
- pelaporan eksplisit bahwa page-table storage belum tersedia.

## Batasan

Belum ada alokasi root page table, penulisan PTE, aktivasi TTBR0, cache/TLB transition, atau pemanggilan nusantara_arm64_mmu_enable_el1(). Aktivasi MMU tetap diblokir sampai sumber page-table memory dan seluruh rentang yang harus tetap dapat diakses saat transisi tersedia serta diuji pada jalur boot ARM64 nyata.
