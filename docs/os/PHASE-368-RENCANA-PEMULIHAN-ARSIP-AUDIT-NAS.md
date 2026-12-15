# Fase 368 — Rencana Pemulihan Arsip Audit NAS

Fase ini menambahkan rencana pemulihan yang terikat pada identitas arsip dan sidik SHA-256 konten aslinya.

## Alur
1. Administrator meminta rencana untuk nama arsip tertentu.
2. Host membaca arsip dari penyimpanan privat, menghitung SHA-256 dan ukuran byte.
3. Sebelum pemulihan, host membaca ulang arsip dan mencocokkan hash serta ukuran dengan rencana.
4. Host memverifikasi dekripsi dan rantai audit.
5. Jurnal aktif harus kosong. Dialog konfirmasi native menampilkan nama arsip, hash, ukuran, dan kondisi terenkripsi.
6. Hanya setelah persetujuan, host melakukan pemulihan atomik.

## Perlindungan
- Rencana tidak menyimpan isi arsip maupun material kunci.
- Perubahan arsip setelah rencana dibuat membatalkan pemulihan.
- Konfirmasi native wajib; tanpa callback host, pemulihan ditolak.
- Arsip sumber tidak dihapus atau ditimpa dan kunci aktif tidak diganti.
- Pengujian menggunakan adapter tiruan; belum menjadi sertifikasi integrasi native lintas sistem operasi.
