# Parser Perintah Shell NUSANTARA

## Status

Parser perintah inti menggunakan Bahasa Indonesia sebagai satu-satunya bahasa perintah bawaan. Parser belum menjadi terminal interaktif kernel dan tidak mengeksekusi perintah secara langsung.

## Contoh perintah kanonis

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

## Kebijakan bahasa

- Mode standar hanya menerima nama perintah kanonis Bahasa Indonesia.
- Alias Inggris seperti `help`, `ls`, `cd`, dan `mkdir` dinonaktifkan secara bawaan.
- Lapisan migrasi atau kompatibilitas boleh mengaktifkan alias secara eksplisit dengan `uraikanPerintahShell(input, { izinkanAliasKompatibilitas: true })`.
- Bantuan, pesan kesalahan, dan nama perintah yang ditampilkan tetap Bahasa Indonesia.
- Aplikasi dan skrip baru NUSANTARA wajib menggunakan nama perintah kanonis.

## Batas keamanan

- Satu masukan hanya boleh berisi satu perintah.
- Pipeline, pengalihan, rangkaian perintah, ekspansi variabel, substitusi perintah, dan eksekusi shell host tidak didukung.
- Token argumen dapat memakai tanda kutip tunggal atau ganda.
- Panjang masukan dibatasi 4096 karakter dan karakter kendali ditolak.
- Perintah penghapusan, mematikan, dan memulai ulang ditandai wajib konfirmasi.
- Parser tidak memberikan otorisasi. Pelaksana wajib memeriksa identitas, kapabilitas, izin berkas, dan status sistem sebelum bertindak.
- Parser tidak mengeksekusi perintah; ia hanya menghasilkan identitas perintah dan argumen yang telah diurai.

## Integrasi berikutnya

Dispatcher harus dihubungkan ke syscall dan layanan ruang pengguna NUSANTARA yang nyata, menetapkan direktori kerja per proses, dan memeriksa izin/capability. Jangan menghubungkan parser ke shell host atau menjalankan masukan pengguna melalui `eval`/subprocess.
