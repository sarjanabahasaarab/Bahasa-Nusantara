# Keterbatasan yang Diketahui Phase 41 — Store Publishing & Digital Signing

1. **Tidak Ada Akses ke Akun Produksi Google Play & App Store Connect**:
   - Pengujian REST API dijalankan terhadap server HTTP loopback lokal menggunakan kunci RSA-2048 dan EC P-256 yang dibuat dinamis saat runtime; unggahan produksi nyata ke `androidpublisher.googleapis.com` maupun `api.appstoreconnect.apple.com` belum dijalankan tanpa kredensial resmi.
2. **Unggah IPA otomatis tersedia melalui runner macOS, tetapi belum diverifikasi produksi**:
   - Runner memakai `xcrun iTMSTransporter` tanpa shell, memeriksa berkas IPA reguler (menolak symlink), ukuran, SHA-256, Key ID, Issuer ID, dan private key `AuthKey_<KEYID>.p8` pada direktori key App Store Connect.
   - Runner hanya mengembalikan sukses jika proses Transporter keluar dengan kode 0. Ini bukan bukti build telah diproses Apple atau tersedia untuk TestFlight; status tetap harus diperiksa melalui App Store Connect.
   - CLI asinkron `MobileCLI.jalankanAsinkron(["store", "ios", "upload", <berkas.ipa>, <versi>, <nomor-build>])` menghubungkan validasi IPA dan runner Transporter. Dispatcher sinkron lama tetap menolak unggah agar tidak mengklaim sukses sebelum proses selesai.
   - Pengujian CI Linux tidak dapat menjalankan Transporter; validasi eksekusi nyata memerlukan macOS, Xcode/Transporter, dan kredensial resmi yang disimpan aman. Atur `APP_STORE_CONNECT_ISSUER_ID`, `APP_STORE_CONNECT_KEY_ID`, dan opsional `APP_STORE_CONNECT_PRIVATE_KEY_PATH`; jangan commit private key.
3. **Transporter / `xcrun altool` membutuhkan macOS**:
   - Alur unggah IPA manual membutuhkan macOS dengan Xcode/Transporter. Workflow CI yang berhasil membangun aplikasi iOS atau menjalankan simulator bukan bukti unggahan ke App Store Connect.
4. **Aset Grafis Toko**:
   - Validasi dimensi ikon & screenshot dalam unit test memeriksa struktur metadata aset (`ScreenshotManager`); verifikasi konten piksel PNG aktual bergantung pada berkas aset lokal proyek.
5. **Status pemrosesan build iOS**:
   - Pembacaan status memakai endpoint App Store Connect `GET /v1/builds` dan wajib memiliki App Store Connect App ID. Status hanya dipetakan dari `processingState` server; build tidak ditemukan atau status tak dikenal menghasilkan galat, bukan status siap TestFlight.
   - Ketersediaan untuk TestFlight berdasarkan status `VALID` hanya mengonfirmasi build telah diproses; aktivasi penguji eksternal dan persetujuan beta tetap memerlukan pemeriksaan terpisah di App Store Connect.

## Bukti pengujian
- Workflow Phase 41 pada commit `314f61a2118bdfa87a8556ec7ab6020845935a6e`: run `49410643932`, berhasil.
- Suite `npm run test:publikasi-v41`: 134/134 lulus.
- Hasil tersebut adalah pengujian otomatis lokal/loopback, bukan transaksi produksi.
