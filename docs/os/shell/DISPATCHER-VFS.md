# Dispatcher Shell NUSANTARA berbasis VFS

## Status

Dispatcher awal menghubungkan parser shell ke `VirtualFileSystem` yang disediakan pemanggil. Dispatcher ini merupakan lapisan runtime awal, bukan shell interaktif kernel dan bukan boundary keamanan kernel.

## Operasi yang tersedia

- `lokasi`: menampilkan direktori kerja sesi.
- `masuk`: berpindah direktori setelah pemeriksaan izin telusur dan validasi tipe direktori.
- `daftar berkas`: membaca daftar entri setelah izin baca dan telusur.
- `buat folder`: membuat direktori baru, menolak tujuan yang sudah ada.
- `hapus berkas`: hanya berkas biasa, pemeriksaan izin dan konfirmasi wajib.
- `salin`: menyalin berkas biasa dengan batas ukuran, pemeriksaan izin sumber/tujuan, dan larangan menimpa berkas yang sudah ada.
- `cari`: pencarian nama terbatas jumlah entri dan kedalaman, melewati lokasi yang tidak diizinkan.
- `bantuan`: menampilkan katalog perintah.

## Operasi yang sengaja belum diaktifkan

- `pindah`: hanya berkas biasa, dalam filesystem yang sama, tidak menimpa tujuan, dan memerlukan izin terpisah untuk sumber serta tujuan. RamFS melakukan rename pada struktur direktori tanpa menyalin isi; filesystem lain yang belum mengimplementasikan `rename` akan menolak operasi.
- `matikan` dan `mulai ulang`: hanya dapat diteruskan jika layanan sistem disediakan pemanggil, izin dan konfirmasi lolos.
- Informasi sistem, proses, memori, dan jaringan memerlukan provider runtime; tanpa provider, dispatcher mengembalikan status layanan belum tersedia.

## Kontrak keamanan

- Pemanggil wajib memasok callback `izinkan` dan `konfirmasi`; dispatcher tidak menganggap akses otomatis diizinkan.
- Callback izin berlaku untuk setiap operasi dan jalur yang relevan, termasuk provider informasi sistem/proses/memori/jaringan.
- Kesalahan callback izin/konfirmasi diperlakukan sebagai penolakan.
- Salin membuat tujuan melalui operasi `create` eksklusif filesystem, menolak berkas tujuan yang sudah ada termasuk pada pemeriksaan akhir, dan membatasi ukuran default 1 MiB.
- Pencarian dibatasi default 1000 entri dan kedalaman 16.
- Tidak ada pemanggilan shell host, `eval`, atau subprocess.
- Model izin VFS saat ini belum terikat ke identitas proses/kernel. Callback otorisasi masih merupakan kebijakan dari integrator, bukan pengganti capability enforcement kernel.

## Pengujian

Tes dispatcher memakai RamFS/VFS dan mencakup navigasi, daftar direktori, pencarian, pembuatan direktori, penyalinan tanpa overwrite, penghapusan dengan izin/konfirmasi, penolakan akses, dan penolakan layanan yang belum terhubung.

Perintah:

```sh
npm run test:os-shell-dispatcher
```

Hasil CI harus diperiksa pada PR; dokumentasi ini tidak menyatakan pengujian telah lulus sebelum runner menjalankannya.


## Kepemilikan file descriptor

VFS runtime kini menyediakan tabel descriptor terpisah per identitas proses melalui `openForProcess`, `readForProcess`, `writeForProcess`, `seekForProcess`, dan `closeForProcess`. Nomor descriptor dapat sama pada dua proses berbeda; operasi hanya mencari descriptor pada tabel pemiliknya. `closeAllForProcess` disediakan untuk pembersihan saat proses berakhir.

**Batas kepercayaan:** `processId` harus berasal dari scheduler/process manager tepercaya di sisi kernel. Jangan meneruskan PID yang dapat dipilih langsung oleh program pengguna. API `open/read/write/close` tanpa argumen proses dipertahankan untuk kompatibilitas lama dan menggunakan ruang descriptor proses 0; API tersebut bukan boundary keamanan untuk syscall multi-proses.

Isolasi descriptor ini merupakan penguatan runtime TypeScript. Penegakan setara di kernel ARM64 native dan pengikatan setiap operasi ke capability path masih merupakan pekerjaan lanjutan; jangan menganggap lapisan native telah selesai.
