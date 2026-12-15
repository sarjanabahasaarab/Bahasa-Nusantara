# Integrasi Android untuk Pusat Aplikasi NAS

Aplikasi Android NUSANTARA menyediakan penyimpanan NAS privat di direktori internal aplikasi:

- `nusantara-nas/catalog`: arsip `.nas` yang diimpor melalui Android Storage Access Framework.
- `nusantara-nas/apps`: direktori aplikasi yang dipasang.
- `nusantara-nas/.nusantara-nas-history`: snapshot versi lokal.
- `nusantara-nas/.nas-transactions`: jurnal pemulihan transaksi pemasangan/pembaruan.
- `nusantara-nas/trusted-publishers.json`: kunci publik penerbit Ed25519 yang dipercaya pada perangkat.

## Host bridge

`NativeNASJavascriptBridge` didaftarkan hanya pada WebView runtime lokal dari aset `file:///android_asset/runtime-host.html`. WebView tidak mengizinkan navigasi URL web eksternal.

Operasi baca yang tersedia untuk runtime:
- `bacaKatalog()`: memeriksa struktur ZIP, manifest, jalur, ukuran, SHA-256 dan metadata tanda tangan.
- `bacaAplikasiTerpasang()`: membaca inventaris instalasi.
- `periksaKesehatan()`: memeriksa integritas seluruh pohon berkas instalasi.
- `bacaRiwayatVersi(id)`: membaca snapshot versi lokal.

Operasi tulis untuk instalasi, pemulihan transaksi, dan perubahan trust store dipanggil hanya dari UI native. Metode tersebut tidak diberi anotasi `@JavascriptInterface`, sehingga JavaScript/WebView tidak dapat memanggil operasi tulis.

## Verifikasi Ed25519 dan trust store

- Metadata `signature.nas.json` diverifikasi terhadap byte asli `manifest.nas.json`, sesuai format penandatanganan NAS pada runtime Node.js NUSANTARA.
- Verifikasi memakai Ed25519 lightweight API dari Bouncy Castle agar kompatibel dengan `minSdk 24`.
- Paket ditolak jika format tanda tangan, fingerprint SHA-256 PEM, kunci publik, atau tanda tangan Ed25519 tidak valid.
- Kunci publik yang disertakan di paket tidak otomatis dipercaya. Pengguna harus memasukkan ID penerbit dan PEM yang diperoleh dari kanal resmi/terpisah melalui menu **Tambahkan penerbit tepercaya**.
- Trust store privat mencocokkan ID penerbit, sidik jari SHA-256 atas teks PEM, dan isi PEM secara persis.
- Menu **Lihat penerbit tepercaya** menampilkan ID dan sidik jari. Kunci privat penerbit tidak pernah disimpan pada perangkat penerima.
- Menu **Cabut kepercayaan penerbit** menerima ID dan sidik jari SHA-256 secara bersamaan; pasangan yang tepat harus cocok agar entri dihapus. Operasi ini hanya mencabut kepercayaan lokal pada perangkat tersebut.
- Setelah dicabut, paket bertanda tangan dari kunci itu tidak lagi memenuhi syarat pemasangan baru. Aplikasi yang sudah terpasang tidak otomatis dihapus atau dinonaktifkan.
- Rotasi kunci kini memakai pernyataan `NUSANTARA-NAS-KEY-ROTATION` versi 1. Perangkat memeriksa tanda tangan Ed25519 atas payload UTF-8 kanonis sebelum mengganti entri trust store.
- Payload yang ditandatangani terdiri dari baris `NUSANTARA-NAS-KEY-ROTATION`, `1`, ID penerbit, fingerprint lama lowercase, fingerprint baru lowercase, lalu PEM kunci baru, dipisahkan LF (`\n`) tanpa LF tambahan di akhir.
- Pembuat pernyataan tersedia melalui `buatPernyataanRotasiKunciNAS(idPenerbit, kunciLama, kunciPublikBaruPEM)` di `src/paket/nas-signature.ts`. Simpan pernyataan JSON yang dihasilkan dan masukkan melalui menu **Rotasi kunci penerbit** pada Android.
- Kunci lama harus masih tepercaya pada perangkat. Pernyataan yang diubah, fingerprint yang tidak cocok, atau tanda tangan yang tidak valid ditolak. Rotasi hanya mengganti trust store lokal; aplikasi terpasang tidak otomatis diperiksa ulang atau dinonaktifkan.

## Kebijakan pemasangan

1. Paket dipilih berdasarkan ID dan versi dari katalog privat; JavaScript tidak mengirim jalur filesystem.
2. Host menyalin paket ke snapshot sementara privat, lalu memvalidasi arsip, manifest, izin, target/ABI, ukuran, dan SHA-256.
3. Paket bertanda tangan hanya boleh dipasang jika tanda tangan valid dan penerbit cocok dengan trust store perangkat.
4. Paket tanpa tanda tangan tetap dapat dipasang setelah persetujuan risiko eksplisit dari pengguna.
5. Paket dengan tanda tangan rusak atau penerbit belum dipercaya selalu ditolak; persetujuan risiko paket unsigned tidak dapat melewati pemeriksaan tanda tangan.
6. Ekstraksi dilakukan ke staging privat, kemudian seluruh pohon berkas diaudit sebelum aktivasi.
7. Pembaruan membuat snapshot versi lama dan menggunakan jurnal transaksi untuk pemulihan best-effort jika proses terhenti.

Pemasangan hanya menyalin dan memvalidasi berkas ke penyimpanan privat. Ini belum menjalankan titik masuk aplikasi, belum menjadi sandbox kernel, belum memberi izin Android otomatis, dan tidak mengubah APK/Android Package Manager.

## Jurnal dan pemulihan transaksi

- Jurnal versi 1 ditulis sebelum direktori aktif dipindahkan; isi jurnal hanya memakai ID aplikasi dan nama direktori staging/previous yang dibangkitkan host.
- File jurnal sementara di-`sync` sebelum diaktifkan melalui rename.
- Saat host dibuka, instalasi aktif yang lolos audit dipertahankan. Jika instalasi aktif tidak sehat dan salinan sebelumnya lolos audit, versi lama dipulihkan.
- Jika bukti integritas tidak cukup, jurnal dan artefak dipertahankan untuk pemeriksaan, bukan dihapus secara spekulatif.
- Pemulihan adalah best-effort; API Java yang digunakan tidak menjamin sinkronisasi metadata direktori untuk seluruh skenario kehilangan daya atau kerusakan filesystem.

## Batasan yang masih ada

- Belum ada eksekusi aplikasi NAS atau sandbox runtime penuh.
- Rotasi bertanda tangan tersedia untuk trust store Android lokal. Distribusi pernyataan rotasi ke seluruh perangkat, pencabutan global, dan pemeriksaan ulang aplikasi yang sudah terpasang tetap menjadi tanggung jawab terpisah.
- Instalasi aplikasi NAS bukan pemasangan APK Android.
- Build Android, pengujian JVM/Gradle, APK/AAB, dan uji emulator harus lulus CI sebelum fitur dinyatakan terverifikasi pada perangkat.

Uji kriptografi native mencakup vektor Ed25519 RFC 8032 dan penolakan manifest yang dimodifikasi.


## Pusat Keamanan NAS

Halaman **Keamanan NAS** pada aplikasi Android menggabungkan hasil baca dari empat sumber lokal:

- katalog paket: jumlah paket, status tanda tangan Ed25519, kecocokan penerbit dengan trust store, dan temuan validasi katalog;
- trust store: ID penerbit serta fingerprint SHA-256 kunci publik yang dipercaya pada perangkat;
- inventaris aplikasi terpasang: jumlah aplikasi yang tercatat;
- audit integritas instalasi: jumlah instalasi sehat/bermasalah dan temuan berkas per aplikasi.

Ringkasan dihitung oleh `NativeNASSecuritySummary` dan gagal-tertutup jika salah satu sumber data tidak berhasil dibaca. Daftar izin yang tampil berasal dari deklarasi izin di manifest NAS; ini bukan bukti bahwa izin Android telah diberikan atau sedang digunakan.

Pusat Keamanan bersifat baca-saja. Tindakan pemasangan, pemulihan, rotasi, dan pencabutan tetap berada di alur UI native terpisah. Pemeriksaan ini bukan pemindai malware, bukan pemantauan proses/izin Android secara langsung, dan bukan sandbox kernel. Audit integritas berkas tidak membuktikan bahwa aplikasi aman dijalankan. Rotasi atau pencabutan kunci tidak otomatis menonaktifkan aplikasi yang telah terpasang.


### Pemeriksaan ulang kepercayaan aplikasi terpasang

Setiap kali `periksaKesehatan()` dijalankan, host memverifikasi ulang `signature.nas.json` aplikasi terpasang terhadap byte `manifest.nas.json`, lalu mencocokkan ID penerbit, fingerprint, dan PEM dengan trust store yang berlaku saat itu. Hasil disertakan per aplikasi melalui field `statusTandaTangan`. Status yang mungkin adalah `valid-tepercaya`, `valid-tidak-tepercaya`, `tanpa-tanda-tangan`, `tanda-tangan-tidak-valid`, atau `trust-store-tidak-tersedia`. Kegagalan membaca trust store dibedakan dari tanda tangan yang rusak; identitas penerbit dan fingerprint turut disertakan jika tersedia.

Dengan demikian, setelah kunci penerbit dicabut atau dirotasi pada perangkat, Pusat Keamanan dapat menandai aplikasi lama yang tanda tangannya masih valid secara kriptografis tetapi tidak lagi dipercaya oleh trust store aktif. Status integritas berkas dan status kepercayaan tanda tangan dilaporkan terpisah: pencabutan/rotasi tidak otomatis menghapus, menghentikan, atau menonaktifkan aplikasi yang sudah terpasang. Pemeriksaan ulang ini terjadi saat audit kesehatan diminta, bukan pemantauan latar belakang.


## Pusat Izin Aplikasi NAS (inventaris deklarasi)

Halaman **Izin** pada aplikasi Android membaca field `izin` dari manifest paket katalog dan aplikasi terpasang. Klasifikasi saat ini:

| Izin NAS | Kelompok | Tingkat perhatian |
| --- | --- | --- |
| `berkas-baca` | Berkas | Rendah |
| `berkas-tulis` | Berkas | Tinggi |
| `jaringan` | Jaringan | Tinggi |
| `kamera` | Sensor perangkat | Tinggi |
| `mikrofon` | Sensor perangkat | Tinggi |
| `lokasi` | Lokasi | Tinggi |
| `notifikasi` | Notifikasi | Sedang |

Tingkat perhatian adalah klasifikasi konservatif untuk membantu peninjauan, bukan hasil analisis perilaku aplikasi. Ringkasan menampilkan jumlah aplikasi, deklarasi izin, serta rincian izin per aplikasi. Izin tidak dikenal ditandai sebagai tidak dikenal dan tidak dianggap aman oleh pusat izin.

**Batas implementasi:** halaman ini hanya inventaris baca-saja. Belum ada penyimpanan keputusan persetujuan per aplikasi, capability broker, pemetaan izin NAS ke Android runtime permissions, atau pemblokiran panggilan kamera/mikrofon/lokasi/jaringan/berkas. Tidak ada klaim bahwa izin sudah ditegakkan saat aplikasi berjalan, karena host Android belum menjalankan aplikasi NAS dengan runtime capability sandbox. Implementasi penegakan izin harus menjadi tahap terpisah dan diuji pada jalur eksekusi nyata sebelum dinyatakan aktif.
