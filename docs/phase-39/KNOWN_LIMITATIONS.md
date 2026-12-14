# Keterbatasan yang Diketahui Phase 39 — Mobile Networking & Cloud Services

1. **Domain Testing `.test` / `.internal` / `*mock*`**:
   - Permintaan HTTP ke hostname berakhiran `.test`, `.internal`, atau mengandung `mock` diselesaikan secara lokal di memori untuk unit testing tanpa koneksi eksternal; semua host lain termasuk `127.0.0.1` / `localhost` melewati `fetch()` nyata dan gagal secara jujur bila server tidak aktif.
2. **Eksekusi Sinkron `permintaanSinkron` pada Skrip `.nusantara`**:
   - Interpreter NUSANTARA saat ini bersifat sinkron; oleh karena itu `seluler.kirimPermintaan` memakai jalur sinkron serta cache sinkron pada transfer berkas, sedangkan soket HTTP/WebSocket TCP asinkron berjalan lewat API TypeScript `async`/`await`.
3. **Layanan Cloud Eksternal & Push Gateway Fisik**:
   - Adaptor S3 mengimplementasikan AWS Signature Version 4 untuk PUT/GET/HEAD/DELETE/ListObjectsV2, termasuk session token, timeout, dan penolakan redirect. Uji fetch mock membuktikan format autentikasi dan alur operasi, tetapi belum membuktikan kompatibilitas terhadap endpoint AWS/S3 produksi.
   - Android memiliki Java bridge FCM dan adapter TypeScript. iOS memiliki APNs manager, WKWebView JavaScript bridge, dan adapter TypeScript. Uji kontrak otomatis tidak membuktikan pengiriman notifikasi dari Firebase/APNs produksi.
   - Deployment tetap memerlukan konfigurasi Firebase Android, Push Notifications entitlement/provisioning iOS, APNs key di server, dan perangkat fisik. Private key APNs tidak boleh disimpan dalam aplikasi.
   - Token push tidak dibuat secara lokal; runtime hanya menerima token yang benar-benar dikembalikan provider native.
4. **Pencabutan Token APNs dan Certificate Pinning Native**:
   - APNs tidak menyediakan API klien untuk menghapus token dari layanan Apple. iOS hanya dapat melakukan unregister lokal; backend harus menonaktifkan token yang tersimpan.
   - Kebijakan TLS runtime Node.js memverifikasi skema HTTPS. Implementasi SPKI SHA-256 pinning tingkat OS pada OkHttp (Android) dan URLSession (iOS) masih belum tersertifikasi.
