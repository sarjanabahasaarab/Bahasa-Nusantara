# Phase 573 — Perencana transaksi metadata GPT

## Hasil

Membuat rencana operasi GPT dengan urutan:
1. Tulis tabel entri GPT cadangan.
2. Tulis header GPT cadangan.
3. Flush dan verifikasi GPT cadangan.
4. Tulis tabel entri GPT primer.
5. Tulis header GPT primer.
6. Flush dan verifikasi GPT primer.
7. Tulis protective MBR paling akhir.
8. Flush dan verifikasi protective MBR.

Setiap rentang diperiksa terhadap tata letak, ukuran sektor, kapasitas perangkat, panjang data, dan tumpang tindih. Buffer data disalin agar perubahan pemanggil setelah perencanaan tidak mengubah rencana.

## Batas keselamatan

Modul ini hanya menyusun langkah; tidak menjalankan write, flush, format, atau operasi disk apa pun. Pelaksana produksi tetap wajib meminta konfirmasi destruktif yang jelas, mengunci identitas perangkat, memeriksa ulang kapasitas/geometri tepat sebelum menulis, menangani kegagalan daya, menjalankan verifikasi baca-balik sungguhan, dan menyediakan pemulihan. Status perangkat nyata dan driver blok belum dibuktikan oleh fase ini.

## Pengujian

Menguji sektor 512/4096, urutan backup-primer-MBR, flush/verifikasi, kapasitas berubah, ukuran sektor salah, posisi rentang salah, dan isolasi buffer.
