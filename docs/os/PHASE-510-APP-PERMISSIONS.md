# Fase 510 — Manajemen Izin Aplikasi

- Menambahkan kontrak host native opsional untuk membaca inventaris izin dan mengubah satu izin.
- Menambahkan validasi daftar izin yang dikenal, ID aplikasi, nilai boolean, batas jumlah entri, dan duplikasi.
- Menambahkan halaman pusat izin aplikasi. Status hanya ditampilkan dari host; perubahan tidak optimistis dan selalu diikuti pembacaan ulang.
- Jika host tidak tersedia atau respons tidak valid, UI menutup seluruh kontrol perubahan.

## Batasan
Penegakan izin tetap tanggung jawab kernel/layanan native. Implementasi host harus meminta otorisasi, menerapkan perubahan atomik, menulis audit persisten, serta menolak izin yang tidak dikenal. UI ini belum mengklaim izin benar-benar ditegakkan oleh kernel.

## Pengujian
`npx tsx pengujian/desktop/uji_izin_aplikasi_fase510.ts`, lint, dan build.
