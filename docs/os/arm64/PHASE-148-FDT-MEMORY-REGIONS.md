# Phase 148 — FDT Memory Region Extraction

## Cakupan
- Membaca token FDT BEGIN_NODE, END_NODE, PROP, NOP, dan END dengan batas struktur.
- Mengambil properti `reg` dari node memori (`device_type = "memory"`) dan anak langsung `/reserved-memory`.
- Mendukung 1 atau 2 cell untuk alamat dan ukuran.
- Menolak token tidak dikenal, kedalaman berlebih, rentang nol/overflow, tuple tidak utuh, kapasitas keluaran kurang, dan string properti yang tidak terminasi.
- Hasil ditulis ke array milik pemanggil; tidak ada heap dan tidak ada mutasi PMM.

## Batasan
Belum menggabungkan extent yang tumpang tindih/berdekatan, belum menerapkan reserve-map firmware sebagai reservation PMM, belum menafsirkan `ranges`, `status`, `no-map`, `linux,usable-memory`, atau node dinamis. Belum terhubung ke `image.S` dan belum mengaktifkan MMU. Input blob tetap wajib memiliki batas panjang yang sah dari kontrak boot.

## Validasi
Workflow khusus mengompilasi dengan C11 ketat dan menjalankan fixture DTB kecil untuk RAM dan reserved-memory.
