# Phase 610 — Linear scan register allocation

## Cakupan
Modul murni `alokasikanRegisterLinearScan` menerima interval hidup [mulai, akhir), mengalokasikan nomor register abstrak secara deterministik, menggunakan ulang register setelah interval berakhir, dan melaporkan interval spill.

## Kontrak
- Input tervalidasi: nama unik, indeks aman nonnegatif, akhir tidak sebelum mulai, jumlah register 1–256.
- Interval dengan akhir <= mulai interval baru dapat berbagi register.
- Ketika semua register terpakai, algoritma memilih interval aktif yang berakhir paling akhir untuk spill jika lebih panjang daripada interval baru; selain itu interval baru di-spill.
- Hasil tidak mengubah input dan memisahkan mapping register dari daftar spill.

## Batasan
Ini allocator interval linear-scan generik, belum terhubung ke lowering NIR dan belum menghasilkan load/store spill ke stack. Ia juga belum membangun interval multi-range untuk CFG/loop, register kelas berbeda, caller/callee-saved constraints, atau register reserved. Jangan gunakan sebagai allocator backend produksi sebelum integrasi dan validasi ABI.

## Pengujian
Tes deterministik untuk reuse, spill interval panjang, spill interval baru, rentang invalid, nilai duplikat, dan jumlah register invalid.
