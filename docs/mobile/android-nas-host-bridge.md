# Integrasi Android untuk Pusat Aplikasi NAS

Aplikasi Android NUSANTARA menyediakan penyimpanan NAS privat di bawah direktori internal aplikasi:

- `nusantara-nas/catalog`: arsip `.nas` yang diimpor pengguna melalui Android Storage Access Framework.
- `nusantara-nas/apps`: direktori aplikasi terpasang (belum ada operasi pemasangan pada tahap ini).
- `nusantara-nas/.nusantara-nas-history`: lokasi riwayat versi lokal.

## Host bridge versi 1

`NativeNASJavascriptBridge` didaftarkan hanya pada WebView runtime lokal yang memuat aset dari `file:///android_asset/runtime-host.html`. Tidak ada URL web eksternal yang diizinkan oleh WebViewClient runtime tersebut.

Operasi yang tersedia:
- `bacaKatalog()`: membaca arsip NAS, memeriksa jalur ZIP, ukuran ekstraksi, identitas manifest, daftar berkas, ukuran dan SHA-256.
- `bacaAplikasiTerpasang()`: membaca manifest aplikasi dari direktori privat.
- `periksaKesehatan()`: mencocokkan berkas instalasi dengan manifest dan mencari berkas tambahan.
- `bacaRiwayatVersi(id)`: membaca snapshot NAS yang valid untuk satu ID aplikasi.

Runtime membungkus hasil JSON native menjadi `window.nusantaraOS.nas` sesuai kontrak `src/paket/nas-host-bridge.ts`. ABI host dideteksi dari `Build.SUPPORTED_ABIS`, sehingga emulator x86_64 tidak dilaporkan keliru sebagai perangkat ARM64.

## Batasan dan keamanan

- Impor hanya menyalin arsip ke katalog privat. Impor **bukan** pemasangan.
- Tidak ada API install, uninstall, update, restore, atau execute pada bridge ini.
- Verifikasi tanda tangan Ed25519 dan trust store penerbit belum diimplementasikan pada host Android. Paket dengan berkas tanda tangan tetap ditandai belum tepercaya.
- UI tidak menerima jalur filesystem dari JavaScript. Direktori dipilih dan dibatasi oleh native host.
- Arsip dibatasi 257 MiB, ekstraksi 256 MiB, dan 5.001 entri; jalur absolut, traversal, serta entri duplikat ditolak.
- Pengujian Android mencakup jalur relatif aman dan validasi Semantic Versioning.

Operasi pemasangan berikutnya wajib memakai kontrak tulis terpisah dengan konfirmasi pengguna, verifikasi tanda tangan menggunakan kunci tepercaya, pemeriksaan target/ABI dan izin, staging, audit pasca-ekstraksi, serta pemulihan transaksi.

## Pemasangan NAS native (tahap awal)

Pusat Aplikasi Android menyediakan pemasangan paket tanpa tanda tangan setelah pengguna menekan konfirmasi khusus pada UI native. Metode pemasangan tidak diberi anotasi `@JavascriptInterface`, sehingga kode JavaScript/WebView tidak dapat memanggil operasi tulis tersebut secara langsung. Paket yang memiliki metadata tanda tangan saat ini ditolak karena verifikasi Ed25519 dan trust store penerbit belum diimplementasikan pada host native Android.

Alur pemasangan:
1. Cari paket berdasarkan ID dan versi dari katalog privat (JavaScript tidak mengirim jalur berkas).
2. Validasi ulang ZIP, manifest, daftar izin, target/ABI, ukuran dan SHA-256.
3. Tolak target PC, ABI yang tidak tersedia, versi sama, dan downgrade.
4. Ekstrak ke direktori staging privat, lalu audit seluruh pohon berkas terhadap manifest.
5. Untuk pembaruan, audit instalasi aktif dan buat snapshot versi lama yang diuji ulang sebagai arsip NAS.
6. Pindahkan versi lama ke direktori pemulihan sementara, aktifkan staging dengan rename, lalu bersihkan direktori sementara.

Pemasangan tidak mengeksekusi titik masuk, tidak memberikan izin Android otomatis, dan tidak mengubah APK/Android Package Manager. Snapshot lokal dibuat sebelum pembaruan. Pemulihan otomatis setelah perangkat mati tepat di antara operasi rename belum dijamin; jurnal pemulihan native dan verifikasi tanda tangan tepercaya tetap menjadi pekerjaan berikutnya.
