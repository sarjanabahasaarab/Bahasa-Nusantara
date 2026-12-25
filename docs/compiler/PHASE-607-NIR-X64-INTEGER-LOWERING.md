# Phase 607 — Lowering NIR integer ke x86-64

## Dukungan saat ini
- ABI System V AMD64 untuk enam parameter integer pertama.
- Fungsi i64 dengan satu basic block dan terminator ret.
- Operasi NIR i64 ADD, SUB, dan MUL.
- Operand parameter, konstanta integer, dan hasil instruksi sebelumnya.
- Penyimpanan/pemulihan register callee-saved yang dipakai.
- Penolakan eksplisit untuk floating point, Phi, percabangan, call, dan tekanan register di luar tujuh lokasi nilai.

## Batasan
Ini adalah lowering subset NIR, bukan compiler umum atau pengganti backend LLVM. Belum ada stack spill, alokasi register berbasis liveness, fungsi multi-blok, branch relocation, call ABI, ELF object writer, atau linker. Hasil harus dipakai hanya untuk subset yang dinyatakan dan belum dianggap siap produksi.

## Pengujian
Jalankan `npm run test:nusantara-x64-lowering-v607`. Tes mencakup bytecode fungsi tambah dua parameter, konstanta, ABI, serta penolakan tipe dan CFG di luar cakupan.

## Tahap berikutnya
Tambahkan decoder/validator bytecode, eksekusi uji fungsi di lingkungan terisolasi, lalu dukungan stack spill dan CFG/relokasi secara bertahap.
