# Fase 293 — Lapisan Compositor Pengelola Berkas

## Tujuan
Menyediakan satu titik integrasi yang menggabungkan adegan dasar Pengelola Berkas, grid dinamis, dan scrollbar dalam urutan gambar yang konsisten.

## Perubahan
- Menambahkan `file-manager-compositor-v1.h/.c`.
- API append menerima controller, selection state, scroll state, buffer perintah gambar, dan jumlah perintah dasar yang sudah ada.
- Grid dinamis ditambahkan lebih dahulu; scrollbar ditambahkan setelah grid agar berada di lapisan paling atas.
- Koordinat tetap relatif terhadap jendela. Renderer jendela bertanggung jawab menambahkan posisi jendela.
- Mempertahankan kapasitas buffer dan menolak argumen/kapasitas tidak valid.
- Memperbaiki terminator string pada pemotongan label di `file-manager-grid-view-v1.c` agar menggunakan karakter NUL C yang benar.

## Batasan
API ini adalah adapter lapisan compositor yang harus dipanggil oleh jalur pembangun adegan jendela. Renderer jendela utama belum otomatis memiliki pointer ke controller/interaksi/scroll state; pemanggil runtime perlu memasok state tersebut. I/O masih menggunakan metadata RAM, bukan penyimpanan persisten.
