# Fase 291 — Scrolling dan Scrollbar Pengelola Berkas

## Implementasi
- Status scroll menyimpan jumlah item, jumlah kolom/baris, viewport, dan indeks awal.
- Mendukung scroll satu baris, satu halaman, Home, dan End.
- Offset selalu disejajarkan ke awal baris dan dibatasi agar tidak melewati halaman terakhir.
- Resize jendela atau perubahan jumlah item menyelaraskan ulang offset tanpa mengubah state seleksi milik interaction controller.
- Scrollbar menghitung ukuran/posisi thumb berdasarkan total dan baris terlihat.
- Drag scrollbar memetakan posisi pointer ke baris awal daftar.

## Validasi
Workflow C11 ketat memakai -Wall -Wextra -Werror -pedantic, ASan, dan UBSan. Tes mencakup 120 item, scroll baris/halaman, drag scrollbar, Home/End, batas akhir, resize, daftar yang menyusut, dan daftar pendek tanpa scrollbar.

## Batasan
Modul menyediakan state dan geometri scrolling. Pengiriman event wheel/gesture dari driver input dan penggambaran scrollbar pada compositor utama tetap menjadi integrasi berikutnya. Seleksi dipertahankan sebagai indeks controller; caller perlu membersihkan seleksi hanya jika item yang dipilih benar-benar dihapus.
