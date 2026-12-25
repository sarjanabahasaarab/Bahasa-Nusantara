# Phase 605 — Verifikasi dominansi penggunaan SSA dan Phi

## Temuan
Pemeriksa SSA sebelumnya menguji dominansi antarblok untuk operand instruksi biasa, tetapi belum memeriksa urutan definisi/penggunaan di blok yang sama. Pemeriksa juga belum memvalidasi bahwa nilai incoming Phi tersedia pada predecessor edge yang sesuai.

## Perbaikan
- Catat posisi setiap instruksi dalam fungsi.
- Tolak penggunaan nilai instruksi sebelum definisinya pada blok yang sama.
- Pastikan nilai incoming Phi didefinisikan pada predecessor atau pada blok yang mendominasi predecessor tersebut.
- Untuk definisi yang berada di predecessor yang sama, pastikan definisi muncul sebelum terminator edge.
- Tambahkan tes regresi untuk urutan definisi/penggunaan yang salah dan nilai Phi yang berasal dari cabang saudara.
- Pemeriksaan incoming Phi juga mendeteksi predecessor duplikat.

## Batasan
Perubahan ini memperkuat verifier SSA NIR. Ini bukan bukti compiler sudah mandiri dari LLVM; backend LLVM tetap menjadi jalur native yang ada saat ini. Backend native mandiri merupakan proyek terpisah.

## Validasi
Wajib lulus lint TypeScript, tes NIR Phase 43, tes compiler dan pipeline native sebelum digabungkan.
