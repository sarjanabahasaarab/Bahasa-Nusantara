# Integrasi Android untuk Pusat Aplikasi NAS

Aplikasi Android NUSANTARA menyediakan penyimpanan NAS privat di bawah direktori internal aplikasi:

- `nusantara-nas/catalog`: arsip `.nas` yang diimpor pengguna melalui Android Storage Access Framework.
- `nusantara-nas/apps`: direktori aplikasi terpasang (belum ada operasi pemasangan pada tahap ini).
- `nusantara-nas/.nusantara-nas-history`: lokasi riwayat versi lokal.
- `nusantara-nas/trusted-publishers.json`: daftar kunci publik Ed25519 penerbit yang dipercaya secara eksplisit pada perangkat.

## Host bridge versi 1

`NativeNASJavascriptBridge` didaftarkan hanya pada WebView runtime lokal yang memuat aset dari `file:///android_asset/runtime-host.html`. Tidak ada URL web eksternal yang diizinkan oleh WebViewClient runtime tersebut.

Operasi yang tersedia:
- `bacaKatalog()`: membaca arsip NAS, memeriksa jalur ZIP, ukuran ekstraksi, identitas manifest, daftar berkas, ukuran dan SHA-256.
- `bacaAplikasiTerpasang()`: membaca manifest aplikasi dari direktori privat.
- `periksaKesehatan()`: mencocokkan berkas instalasi dengan manifest dan mencari berkas tambahan.
- `bacaRiwayatVersi(id)`: membaca snapshot NAS yang valid untuk satu ID aplikasi.

Runtime membungkus hasil JSON native menjadi `window.nusantaraOS.nas` sesuai kontrak `src/paket/nas-host-bridge.ts`. ABI host dideteksi dari `Build.SUPPORTED_ABIS`, sehingga emulator x86_64 tidak dilaporkan keliru sebagai perangkat ARM64.

## Batasan dan keamanan

- Impor menyalin arsip ke katalog privat; pemasangan adalah operasi native terpisah yang memerlukan konfirmasi UI.
- Belum tersedia uninstall, eksekusi aplikasi NAS, atau pemulihan versi manual pada host Android.
- Tanda tangan Ed25519 diverifikasi dengan Bouncy Castle lightweight API agar kompatibel dengan Android minSdk 24.
- Trust store lokal mencocokkan ID penerbit, sidik jari SHA-256 PEM, dan isi kunci publik; kunci hanya ditambahkan setelah konfirmasi pengguna melalui UI native.
- UI tidak menerima jalur filesystem dari JavaScript. Direktori dipilih dan dibatasi oleh native host.
- Arsip dibatasi 257 MiB, ekstraksi 256 MiB, dan 5.001 entri; jalur absolut, traversal, serta entri duplikat ditolak.
- Pengujian Android mencakup jalur relatif aman dan validasi Semantic Versioning.

Operasi pemasangan dan perubahan trust store memakai metode native yang tidak diberi anotasi `@JavascriptInterface`; WebView tidak dapat memanggil operasi tulis tersebut secara langsung.

## Pemasangan NAS native (tahap awal)

Pusat Aplikasi Android mendukung dua jalur: paket tanpa tanda tangan memerlukan persetujuan risiko eksplisit; paket bertanda tangan hanya dapat dipasang jika tanda tangan Ed25519 valid dan kunci penerbit telah ditambahkan ke trust store perangkat melalui UI native. Metode pemasangan dan perubahan trust store tidak diberi anotasi `@JavascriptInterface`.

Alur pemasangan:
1. Cari paket berdasarkan ID dan versi dari katalog privat (JavaScript tidak mengirim jalur berkas).
2. Validasi ulang ZIP, manifest, daftar izin, target/ABI, ukuran dan SHA-256.
3. Tolak target PC, ABI yang tidak tersedia, versi sama, dan downgrade.
4. Ekstrak ke direktori staging privat, lalu audit seluruh pohon berkas terhadap manifest.
5. Untuk pembaruan, audit instalasi aktif dan buat snapshot versi lama yang diuji ulang sebagai arsip NAS.
6. Pindahkan versi lama ke direktori pemulihan sementara, aktifkan staging dengan rename, lalu bersihkan direktori sementara.

Pemasangan tidak mengeksekusi titik masuk, tidak memberikan izin Android otomatis, dan tidak mengubah APK/Android Package Manager. Snapshot lokal dibuat sebelum pembaruan. Jurnal transaksi native menangani pemulihan best-effort saat host dibuka kembali, tetapi tidak menjamin durability terhadap semua jenis kehilangan daya atau kerusakan filesystem.

## Jurnal transaksi dan pemulihan setelah aplikasi berhenti

- Setiap pemasangan/pembaruan menulis jurnal versi 1 di direktori privat `.nas-transactions` sebelum direktori aktif dipindahkan.
- Jurnal hanya memuat ID aplikasi dan nama direktori staging/previous yang dibangkitkan host; semua nama diverifikasi dengan pola ketat dan canonical path di bawah `apps`.
- File jurnal ditulis ke file sementara, di-`sync`, lalu diaktifkan melalui rename.
- Pada pembukaan host, jurnal tertunda diperiksa otomatis. Instalasi aktif yang lolos audit dipertahankan; jika instalasi aktif hilang/tidak sehat dan salinan `.previous` lolos audit, versi lama dipulihkan.
- Jika bukti integritas tidak cukup, host mempertahankan jurnal dan direktori terkait untuk pemeriksaan manual; tidak menghapus data secara spekulatif.
- UI Pusat Aplikasi menyediakan tindakan pemulihan ulang dan menampilkan jumlah transaksi yang dipulihkan serta jurnal tertunda.

Catatan: sinkronisasi file jurnal dan rename memberi pemulihan best-effort untuk proses yang terhenti, tetapi jaminan durability terhadap semua jenis kehilangan daya/perangkat tidak diklaim karena sinkronisasi metadata direktori lintas filesystem Android tidak dijamin oleh API Java yang digunakan. Verifikasi tanda tangan Ed25519/trust store dan pemulihan lintas kerusakan filesystem tetap belum tersedia.

## Verifikasi penerbit Ed25519 dan trust store

- Metadata `signature.nas.json` diverifikasi terhadap byte asli `manifest.nas.json`, menggunakan format yang sama dengan penandatangan NUSANTARA berbasis Node.js.
- Verifikasi menggunakan Ed25519 lightweight API dari Bouncy Castle; paket tetap ditolak jika tanda tangan rusak, sidik jari PEM tidak cocok, atau metadata tidak valid.
- Kunci publik tidak dipercaya otomatis hanya karena disertakan dalam paket. Pengguna harus memasukkan ID penerbit dan PEM yang diperoleh melalui kanal resmi/terpisah di menu **Tambahkan penerbit tepercaya**.
- Trust store privat mencatat ID penerbit, sidik jari SHA-256 atas teks PEM, dan kunci publik. Pencocokan mensyaratkan ketiganya identik.
- Menu **Lihat penerbit tepercaya** hanya menampilkan identitas dan sidik jari, bukan kunci privat (kunci privat tidak pernah disimpan pada perangkat penerima).
- ID penerbit yang sama tidak dapat diam-diam dipasangkan dengan kunci berbeda; rotasi kunci belum disediakan dan memerlukan alur khusus.
- Paket tanpa tanda tangan masih dapat dipasang hanya setelah konfirmasi risiko. Paket bertanda tangan tetapi tidak tepercaya atau tanda tangannya tidak valid selalu ditolak.
- Pemasangan tetap hanya menyalin dan memvalidasi berkas; eksekusi NAS dan sandbox runtime penuh belum tersedia.

Uji kriptografi native memakai vektor resmi RFC 8032 Ed25519. Build Android, pengujian JVM/Gradle, dan uji emulator tetap harus lulus CI sebelum fitur dianggap terverifikasi pada perangkat.
