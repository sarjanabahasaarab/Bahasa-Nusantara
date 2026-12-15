# Keterbatasan yang Diketahui Phase 42 — OTA Updates & Secure Update System

1. **Google Play In-App Updates & Apple App Store Native SDK**: Kelas integrasi saat ini memvalidasi kontrak dan deep-link/ketersediaan; pengujian Play Core Android atau StoreKit iOS nyata masih **BELUM DIVERIFIKASI**.
2. **Penyimpanan Persisten Perangkat**: `ActivationManager` dan `RollbackManager` mengelola state berkas aktif dan cadangan rollback selama runtime; persistensi disk terenkripsi per perangkat bergantung pada jembatan runtime target.
3. **Distribusi CDN HTTPS Produksi**: Pengunduhan dan tanda tangan Ed25519 nyata telah diuji melalui server HTTP loopback; validasi sertifikat TLS dan operasi CDN eksternal memerlukan lingkungan produksi.
4. **Perangkat Fisik**: OTA level OS/perangkat belum diuji pada ponsel Android/iOS fisik. Emulator atau server loopback tidak menggantikan bukti perangkat fisik.
5. **Bukti regresi terbaru**: GitHub Actions run `49416650287` menjalankan Node.js 22, `npm ci`, `npm run lint`, dan `npm run test:pembaruan-v42`; hasil suite **30/30 lulus**. Ini membuktikan regresi kode pada runner Linux, bukan integrasi toko/CDN produksi.
