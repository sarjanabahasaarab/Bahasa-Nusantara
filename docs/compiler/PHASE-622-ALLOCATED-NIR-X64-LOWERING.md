# Phase 622 — Lowering NIR dengan Alokasi Register dan Spill

Phase ini menambahkan lowerer x86-64 yang menggunakan rencana linear-scan Phase 621 dan jalur eksplisit `PipelineNativeNusantara.kompilasiDenganAlokasi()`.

## Perilaku
- Memindahkan parameter dari register argumen System V AMD64 ke lokasi alokasi.
- Memuat operand dari register atau slot spill.
- Mengeluarkan ADD, SUB, dan IMUL untuk operasi NIR i64.
- Menyimpan hasil spill dan memuatnya kembali saat digunakan.
- Menyimpan dan memulihkan register callee-saved.
- Menghasilkan objek ELF, melakukan link statis, dan membangun ELF executable melalui pipeline native.

## Batasan
Satu basic block, tanpa Phi/cabang/call, maksimum enam parameter register, operasi ADD/SUB/MUL i64. Jalur `kompilasi()` yang lama tetap dipertahankan. Ini belum membuktikan executable berjalan pada kernel NUSANTARA; loader/runtime dan pengujian QEMU end-to-end masih diperlukan.

## Uji
`npm run test:nusantara-x64-allocated-lowering-v622`
