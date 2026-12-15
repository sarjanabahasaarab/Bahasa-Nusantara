# Fase 496 — Validasi rentang I/O RamFS

## Masalah
RamFS menerima offset dan panjang tanpa validasi penuh. Offset negatif, pecahan, nilai non-finite, atau penjumlahan rentang yang overflow dapat menghasilkan perilaku TypedArray yang tidak konsisten atau exception. Alokasi buffer besar juga dapat melempar exception keluar dari operasi filesystem.

## Perubahan
- Validasi offset dan panjang baca sebagai integer aman non-negatif.
- Tolak overflow pada perhitungan `offset + length` dan `offset + data.byteLength`.
- Validasi offset tulis dan tipe data sebelum mengubah berkas.
- Penulisan kosong menjadi no-op yang tidak memperbesar berkas dan tidak mengubah waktu modifikasi.
- Tangkap kegagalan alokasi buffer dan kembalikan `-1` tanpa mengganti isi berkas lama.
- Tambahkan pengujian regresi untuk nilai negatif, pecahan, NaN, Infinity, overflow, no-op, dan kegagalan alokasi.

## Batasan
Pengujian ini memvalidasi implementasi RamFS dalam runtime TypeScript/Node. Ini bukan bukti ketahanan penyimpanan persisten, ketahanan listrik, atau pengujian perangkat ARM64 fisik.
