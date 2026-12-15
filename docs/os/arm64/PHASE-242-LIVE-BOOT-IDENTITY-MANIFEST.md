# Phase 242 — Manifest Identitas Boot ARM64

Status: **jalur manifest W^X, pemetaan identitas, preflight, dan aktivasi MMU telah diimplementasikan; sertifikasi boot runtime penuh tetap mengikuti bukti QEMU pada commit yang diuji.**

## Implementasi yang sudah tersedia

### Pemisahan linker dan perlindungan W^X

Linker script `src/runtime/os/arch/arm64/image.ld` memisahkan section berikut pada batas halaman:

- `.text`: halaman executable kernel;
- `.rodata`: read-only dan non-executable;
- `.data`: writable dan non-executable;
- `.stack`: stack boot/exception khusus, writable dan non-executable;
- `.bss`: workspace statis, writable dan non-executable.

Simbol linker `_text_start/_text_end`, `_rodata_start/_rodata_end`, `_data_start/_data_end`, `_stack_start/_stack_end`, dan `_bss_start/_bss_end` dibaca oleh `boot-main.c`. `boot-identity-linker-layout.c` memvalidasi alignment, rentang, urutan, dan membangun role terpisah. Uji Phase 243 memeriksa permission descriptor: text executable pada EL1, sementara rodata/data/stack/BSS non-executable dengan permission tulis yang sesuai.

### Sumber boot dan page-table pool

`boot-identity-sources.c` membangun manifest dari section linker, DTB aktual, dan UART. Metadata PMM serta workspace FDT statis dihitung tercakup melalui pemetaan BSS yang writable dan non-executable; hal ini bukan klaim bahwa setiap objek memperoleh halaman terpisah.

Page-table pool dialokasikan melalui PMM, lalu ditambahkan ke manifest oleh `nusantara_arm64_boot_identity_sources_build_linker_complete`. Uji Phase 244 memeriksa rentang linker, DTB, UART, page-table pool, dan kasus input tidak valid.

### Framebuffer dan aktivasi MMU

Jika FDT menyediakan framebuffer yang valid, boot path mengklasifikasikan memorinya, menerbitkan handoff, lalu menambahkan rentang framebuffer ke manifest. RAM-backed framebuffer memakai Normal-NC AttrIdx 2; device memory memakai Device-nGnRE AttrIdx 1. Rentang ini tidak dimasukkan sebagai RAM bebas PMM.

Jalur boot kemudian:
1. menerapkan manifest ke page-table;
2. menjalankan MMU activation preflight;
3. memvalidasi handoff untuk exception vector, stack exception, dan transition code;
4. memasang exception vector;
5. mengaktifkan MMU EL1 dan memeriksa bahwa MMU benar-benar aktif;
6. setelah translasi aktif, mengaktifkan framebuffer display path.

Uji Phase 245 memeriksa mapping framebuffer RAM-backed dan device-memory, atribut memori, izin non-executable, serta preflight.

## Batas bukti dan hal yang belum boleh diklaim

- Ketiga workflow Phase 243, 244, dan 245 mengompilasi pengujian C11 dengan `-Wall -Wextra -Werror -pedantic` dan menjalankan binary hasil kompilasi. Ini membuktikan kontrak host-side pada kasus yang diuji, bukan boot perangkat fisik.
- Keberadaan jalur aktivasi MMU di `boot-main.c` bukan dengan sendirinya bukti bahwa setiap konfigurasi firmware/QEMU berhasil melewatinya.
- Keberhasilan kontrak ARM64/QEMU virt pada workflow umum tidak otomatis membuktikan framebuffer tampil atau desktop berjalan pada perangkat ARM64 nyata.
- Status boot runtime harus diperbarui hanya setelah log serial dan sentinel pada workflow QEMU yang menguji commit terkait menunjukkan seluruh tahap yang diwajibkan, termasuk `NUSANTARA_ARM64_MMU_ENABLED` dan aktivasi display bila framebuffer tersedia.
- Pengujian simulator/QEMU bukan sertifikasi dukungan perangkat ARM64 fisik, driver GPU, layar sentuh, Wi-Fi, modem, atau manajemen daya ponsel.

## Berkas implementasi dan pengujian

- `src/runtime/os/arch/arm64/image.ld`
- `src/runtime/os/arch/arm64/boot-identity-linker-layout.c`
- `src/runtime/os/arch/arm64/boot-identity-sources.c`
- `src/runtime/os/arch/arm64/boot-identity-framebuffer.c`
- `src/runtime/os/arch/arm64/boot-main.c`
- `pengujian/os/uji_arm64_boot_identity_linker_layout_fase243.c`
- `pengujian/os/uji_arm64_boot_identity_sources_linker_fase244.c`
- `pengujian/os/uji_arm64_boot_identity_framebuffer_fase245.c`
- `.github/workflows/arm64-linker-wx-identity-phase243.yml`
- `.github/workflows/arm64-boot-identity-sources-linker-phase244.yml`
- `.github/workflows/arm64-framebuffer-identity-phase245.yml`

**Kesimpulan:** fondasi implementasi manifest boot ARM64 jauh lebih maju daripada catatan awal Phase 242. Namun, status selesai penuh tetap menunggu bukti boot runtime pada commit terkini dan pengujian framebuffer/display yang relevan.