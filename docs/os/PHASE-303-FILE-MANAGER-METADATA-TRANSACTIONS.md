# Fase 303 — Transaksi Metadata Pengelola Berkas

## Perubahan
- Menambahkan serialisasi metadata direktori/berkas dalam format biner terbatas.
- Menambahkan transaksi add, copy, move, rename, dan delete.
- Seluruh snapshot metadata ditulis melalui jurnal redo Fase 301 (write-ahead + flush).
- Recovery memutar ulang jurnal lalu memuat ulang metadata ke store RAM.
- Validasi kapasitas, rentang metadata/jurnal, jumlah entri, panjang path, dan jenis entri.

## Batasan
- Snapshot metadata masih satu wilayah berkesinambungan; bukan filesystem lengkap.
- Satu transaksi redo aktif pada satu waktu; belum ada penguncian antar-core atau batching.
- Direktori hanya dapat ditambah; operasi rename/move/delete direktori rekursif belum didukung.
- Driver eMMC/NVMe/SD, partisi, dan integrasi startup kernel masih tahap berikutnya.
