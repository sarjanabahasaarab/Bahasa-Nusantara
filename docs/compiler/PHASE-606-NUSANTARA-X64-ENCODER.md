# Phase 606 — Fondasi encoder kode mesin x86-64 NUSANTARA

## Tujuan
Memulai backend kode mesin x86-64 milik NUSANTARA secara bertahap, tanpa memanggil assembler host, shell, atau LLVM untuk encoding instruksi dasar.

## Implementasi
Modul `NusantaraX64Encoder` menyediakan subset awal:
- `mov r64, r/m64` untuk register ke register.
- `add r/m64, imm32`.
- `sub r/m64, imm32`.
- `imul r64, r/m64`.
- `ret`.
- Penggabungan bytecode instruksi secara deterministik.

Encoder memvalidasi nomor register dan rentang immediate signed 32-bit. REX.W/R/B ditangani untuk register umum termasuk R8–R15.

## Batasan eksplisit
Ini baru encoder instruksi dasar, bukan compiler NIR ke kode mesin. Belum tersedia alokasi register, calling convention, stack frame, branch relocation, simbol, ELF object writer, linker, debug info, atau dukungan instruksi floating-point/SIMD. LLVM backend yang sudah ada tetap jalur native utama sampai pengganti diuji menyeluruh.

## Pengujian
Tes byte-per-byte untuk encoding register rendah/tinggi, operasi aritmetika, return, gabungan instruksi, dan penolakan operand di luar rentang.

## Tahap lanjutan
Bangun assembler internal dengan label/relokasi, lalu instruction selection dari subset NIR integer, register allocator, ABI NUSANTARA, ELF writer, dan uji eksekusi QEMU.
