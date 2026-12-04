# Parser Perintah Shell NUSANTARA

## Status

Tersedia prototipe parser perintah inti dengan Bahasa Indonesia sebagai nama perintah kanonis. Parser ini belum menjadi terminal interaktif kernel dan belum menjalankan operasi sistem.

## Contoh

```text
nusantara> bantuan
nusantara> info sistem
nusantara> daftar berkas /
nusantara> masuk /rumah/pengguna
nusantara> buat folder dokumen
nusantara> cari "laporan akhir"
nusantara> daftar proses
nusantara> info memori
nusantara> info jaringan
nusantara> bersihkan
```

Alias Inggris seperti `help`, `ls`, `cd`, dan `mkdir` diterima untuk kompatibilitas. Nama kanonis dan keluaran bantuan tetap Bahasa Indonesia.

## Batas keamanan

- Satu masukan hanya boleh berisi satu perintah.
- Pipeline, pengalihan, rangkaian perintah, ekspansi variabel, substitusi perintah, dan eksekusi shell host tidak didukung.
- Token argumen dapat memakai tanda kutip tunggal atau ganda.
- Panjang masukan dibatasi 4096 karakter dan karakter kendali ditolak.
- Perintah penghapusan, mematikan, dan memulai ulang ditandai wajib konfirmasi.
- Parser tidak memberikan otorisasi. Pelaksana kelak wajib memeriksa identitas, kapabilitas, izin berkas, dan status sistem sebelum bertindak.
- Parser tidak mengeksekusi perintah; ia hanya menghasilkan identitas perintah dan argumen yang telah diurai.

## Integrasi berikutnya

Pengembangan selanjutnya harus menghubungkan dispatcher ke syscall dan layanan ruang pengguna yang nyata, menetapkan direktori kerja per proses, memeriksa izin/capability, dan menguji operasi VFS. Jangan menghubungkan parser langsung ke shell host atau menjalankan masukan pengguna melalui `eval`/subprocess.
