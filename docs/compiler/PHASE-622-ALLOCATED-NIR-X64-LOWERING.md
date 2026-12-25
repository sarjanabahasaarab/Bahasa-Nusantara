# Phase 622 — Lowering NIR dengan Alokasi Register dan Spill

Phase ini menambahkan lowerer x86-64 terpisah yang menggunakan rencana linear-scan Phase 621.

## Perilaku
- Memindahkan parameter dari register argumen System V AMD64 ke lokasi alokasi.
- Memuat operand yang dialokasikan ke register atau slot spill.
- Mengeluarkan ADD, SUB, dan IMUL untuk operasi NIR i64.
- Menyimpan hasil yang ter-spill dan memuatnya kembali ketika digunakan.
- Menyimpan dan memulihkan register callee-saved yang dipakai.
- Mengembalikan hasil melalui RAX.

## Batasan
Satu basic block, tanpa Phi/cabang/call, maksimum enam parameter register, operasi ADD/SUB/MUL i64. Ini belum mengintegrasikan lowerer baru ke pipeline produksi lama; pemanggil dapat memilih kelas lowerer baru secara eksplisit. Tidak ada klaim bahwa executable telah dijalankan pada kernel NUSANTARA sampai loader/runtime dan uji QEMU end-to-end tersedia.

## Uji
`npm run test:nusantara-x64-allocated-lowering-v622`
