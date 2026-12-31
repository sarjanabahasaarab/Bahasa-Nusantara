# Phase 725 — Native init ELF64 seed artifact

## Implementasi
- `src/runtime/os/userland/init.c` adalah sumber program init native freestanding x86_64.
- `scripts/build-system-seed.ts` mengompilasinya sebagai ELF64 statis pada alamat virtual user `0x00400000` dan memasukkannya sebagai `/init` executable ke arsip CPIO newc.
- Metadata rilis dan boot-status menyatakan `INIT-ELF-PREPARED-NOT-LAUNCHED`.
- `nus_system_seed_validate()` kini memvalidasi header ELF64 little-endian, ET_EXEC, mesin x86_64, tabel program header yang terbatas, batas berkas/memori, rentang alamat user, serta entry point di dalam segmen PT_LOAD executable. PT_INTERP dan PT_DYNAMIC ditolak.

## Batas runtime
Ini membuat artefak `/init` yang nyata dan memvalidasi struktur binarnya di kernel. Ini **belum** menghubungkan pemuatan ELF dari initramfs ke pemetaan address space dan transisi IRETQ Ring 3. Kernel belum meluncurkan program ini. Tidak boleh menyebutnya sebagai userspace yang sudah berjalan atau rootfs persisten.

## Pengujian
- `bash pengujian/os/uji_system_seed_archive_fase645.sh`
- `bash pengujian/os/uji_system_seed_contract_fase692.sh`

Tes kontrak memakai ELF64 fixture valid, locale salah, dan mode `/init` yang tidak executable untuk memastikan kegagalan ditolak.
