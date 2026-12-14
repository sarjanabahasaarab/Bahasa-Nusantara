# Keterbatasan yang Diketahui Phase 39 — Mobile Networking & Cloud Services

1. **Domain Testing `.test` / `.internal` / `*mock*`**:
   - Permintaan HTTP ke hostname berakhiran `.test`, `.internal`, atau mengandung `mock` diselesaikan secara lokal di memori untuk unit testing tanpa koneksi eksternal; semua host lain termasuk `127.0.0.1` / `localhost` melewati `fetch()` nyata dan gagal secara jujur bila server tidak aktif.
2. **Eksekusi Sinkron `permintaanSinkron` pada Skrip `.nusantara`**:
   - Interpreter NUSANTARA saat ini bersifat sinkron; oleh karena itu `seluler.kirimPermintaan` memakai jalur sinkron (`permintaanSinkron`) serta cache sinkron pada transfer berkas, sedangkan soket HTTP/WebSocket TCP asinkron berjalan lewat API TypeScript `async`/`await`.
3. **Layanan Cloud Eksternal & Push Gateway Fisik**:
   - Adaptor S3 kini mengimplementasikan AWS Signature Version 4 untuk PUT/GET/HEAD/DELETE/ListObjectsV2, termasuk session token, timeout, dan penolakan redirect. Uji menggunakan fetch mock membuktikan format autentikasi dan alur operasi, tetapi belum membuktikan kompatibilitas terhadap endpoint AWS/S3 produksi.
   - Supabase/Firebase, bridge native gateway APNs/FCM, serta certificate pinning native belum disertifikasi end-to-end karena kredensial layanan dan perangkat fisik belum tersedia. Token push tidak lagi direkayasa secara lokal; runtime menunggu token yang benar-benar diterbitkan adapter FCM/APNs.
4. **Pembatasan Certificate Pinning Native**:
   - Kebijakan `validasiTLS` di runtime Node.js memverifikasi skema `https://` dan menolak host eksternal HTTP polos; implementasi *SPKI SHA-256 certificate pinning* tingkat sistem operasi bergantung pada runtime native OkHttp (Android) dan `URLSession` (iOS).
