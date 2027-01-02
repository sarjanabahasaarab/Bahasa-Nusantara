# Phase 834 — Kontrak preservasi entry/return syscall bootstrap

## Tujuan
Menambahkan regression test struktural untuk urutan instruksi entry syscall x86-64 yang sudah ada. Fase ini tidak membuat handler kedua dan tidak mengubah bytecode produksi.

## Yang diuji
- Entry melakukan SWAPGS dan CLD.
- RSP pengguna disimpan ke GS-local sebelum RSP diganti dengan stack kernel.
- Frame menyimpan RCX, R11, RBX, dan RDX dalam urutan yang cocok dengan offset frame: RDX +0, RBX +8, R11 +16, RCX +24.
- Jalur return membaca RIP dari offset +24, memulihkan register, memulihkan RSP pengguna, melakukan SWAPGS, lalu SYSRETQ.

## Batas klaim
Ini adalah pemeriksaan struktur bytecode yang dihasilkan. Ia tidak membuktikan preservasi seluruh register sesuai ABI yang dipilih, ketahanan terhadap NMI/re-entrancy, integrasi dispatcher C, validasi semua kondisi SYSRETQ, ataupun eksekusi hardware. QEMU tetap menjadi gerbang eksekusi.

## Cara menjalankan
`npm run test:syscall-entry-preservation-v834`
