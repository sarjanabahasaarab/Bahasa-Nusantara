# Fase 339 — Alur Pemasangan dan Penghapusan Aplikasi NAS

## Yang ditambahkan
- Alur memilih paket `.NAS` melalui pemilih berkas milik host, kemudian menampilkan pratinjau metadata.
- Pemeriksaan status tanda tangan Ed25519, kepercayaan penerbit, kecocokan target, ukuran, dan izin yang diminta.
- Persetujuan izin satu per satu sebelum pemasangan.
- Penghapusan aplikasi dengan memilih aplikasi terpasang dan mengetik ulang ID aplikasi sebagai konfirmasi.
- Kontrak UI-host memakai token pratinjau, bukan jalur filesystem arbitrer dari browser.
- Validasi respons host dan penanganan kegagalan tanpa mengklaim operasi berhasil.

## Kontrak host API v1
`window.nusantaraNative.nas` menyediakan:
- `pratinjauPemasangan()` — host membuka pemilih paket, memeriksa paket, dan mengembalikan token pratinjau singkat beserta manifest, penerbit, status kepercayaan, target, dan izin.
- `pasang({ idPratinjau, izinDisetujui })` — host memverifikasi ulang token dan persetujuan, kemudian memasang paket.
- `hapus({ idAplikasi, konfirmasiId })` — host memastikan ID cocok dengan instalasi yang terdaftar sebelum menghapus.

Host wajib memakai trust store resmi, menolak tanda tangan tidak valid atau penerbit tidak tepercaya, memeriksa target/ABI dan dependensi, mengisolasi staging, memverifikasi integritas payload, mencatat jurnal transaksi dan audit, serta memulihkan instalasi jika transaksi gagal. Host tidak boleh mempercayai status `dapatDipasang` dari UI; keputusan akhir selalu dilakukan ulang di host.

## Batasan
Implementasi UI dan gerbang kontrak sudah tersedia, tetapi host desktop yang mengimplementasikan API `nusantaraNative.nas` belum terhubung pada aplikasi desktop. Jika layanan host tidak tersedia, tombol pemilihan paket dan penghapusan tidak dapat menjalankan operasi sistem. Fitur tidak membuat simulasi pemasangan dan tidak menghapus berkas dari browser.

## Pengujian
`npm run test:desktop-nas-operations-v339` menguji host tidak tersedia, token/konfirmasi tidak valid, pemasangan/penghapusan melalui kontrak, penerbit tidak tepercaya, dan izin tidak dikenal.
