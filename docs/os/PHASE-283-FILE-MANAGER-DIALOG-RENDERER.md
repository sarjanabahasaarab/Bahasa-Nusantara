# Fase 283 — Render Dialog Pengelola Berkas

## Perubahan
- Menambahkan pembangun perintah gambar untuk dialog Salin, Pindah, dan Ganti Nama.
- Panel modal menampilkan judul operasi, nama berkas sumber, kolom tujuan/nama, serta tombol Batal dan aksi utama.
- Dialog digambar hanya ketika model dialog berstatus terbuka.
- Teks dibatasi agar aman untuk renderer desktop ASCII yang sudah tersedia.
- Pengujian memeriksa panel, elemen sumber, tombol, kondisi tertutup, kapasitas buffer, dan ukuran layar minimum.

## Integrasi
Pembangun menghasilkan perintah gambar dalam koordinat lokal jendela Pengelola Berkas. Pemanggil harus menambahkan perintah setelah scene dasar dan menerjemahkan koordinat lokal ke posisi jendela, sama seperti overlay interaksi Fase 280.

## Batasan
- Ini adalah renderer perintah gambar; belum menghubungkan klik tombol ke model dialog atau menyediakan keyboard untuk mengedit kolom.
- Kolom tujuan/nama menampilkan nilai yang sudah diberikan model; pemilih folder visual dan pengetikan langsung menjadi pekerjaan fase berikutnya.
- Operasi masih memodifikasi metadata RAM, bukan byte berkas pada disk/FAT atau penyimpanan Android.
