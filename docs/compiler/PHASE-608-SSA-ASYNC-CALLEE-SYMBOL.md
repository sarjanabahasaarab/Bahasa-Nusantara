# Perbaikan SSA — simbol fungsi pada async.start

## Masalah
CI Phase 46 menunjukkan NIR verifier menolak fungsi yang memakai hasil `async.start` dengan callee berupa referensi `NIRFunction`. Referensi fungsi adalah simbol callable, bukan instruksi lokal yang didefinisikan di basic block pemanggil; karena itu ia tidak harus mendominasi penggunaan sebagai nilai SSA lokal.

## Perbaikan
Pengecualian dibuat sangat sempit: hanya operand pertama dari opcode `async.start` yang merupakan instance `NIRFunction` diperlakukan sebagai simbol fungsi. Operand argumen async tetap melewati pemeriksaan dominansi dan urutan definisi/penggunaan SSA.

## Validasi
Regresi direproduksi oleh pengujian Phase 46 `uji_actor_fase46.ts`, bagian pembuatan dan verifikasi instruksi konkurensi NIR. Wajib jalankan kembali Phase 46, NIR Phase 43, dan pipeline QEMU setelah PR dibuat.
