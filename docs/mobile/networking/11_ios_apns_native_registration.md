# Native APNs iOS — Phase 39

`NativePushManager` meminta izin melalui `UNUserNotificationCenter`, mendaftarkan aplikasi ke remote notifications, dan menerima device token asli melalui `UIApplicationDelegate`. Token diubah menjadi representasi heksadesimal dan tidak pernah dibuat secara lokal.

## Jembatan ke runtime
Host iOS menyediakan `WKWebView` dengan `WKScriptMessageHandler` bernama `nusantaraPush`. Bridge mengekspos `window.NusantaraPushBridge.daftarkan(callbackId)`; hasil dikembalikan melalui `window.__nusantaraIOSPushResult(callbackId, result)`. Pesan hanya diterima dari main frame dan callback ID divalidasi. Adapter `AdaptorIOSMobile` memvalidasi provider APNs, token, timeout, dan kegagalan bridge.

## Konfigurasi deployment
- Aktifkan Push Notifications capability pada target iOS dan pastikan entitlement/provisioning profile sesuai.
- Aktifkan Background Modes / Remote notifications bila aplikasi memerlukan pemrosesan push di latar belakang.
- Konfigurasikan APNs key pada provider/server pengirim; jangan menyimpan private key APNs di aplikasi.
- Build dan uji pada perangkat iOS fisik. Simulator tidak membuktikan delivery APNs produksi.

## Batasan penting
APNs tidak menyediakan API klien untuk menghapus token dari layanan Apple. Bridge sengaja mengembalikan galat `APNS_SERVER_REVOCATION_REQUIRED` untuk operasi pencabutan; backend aplikasi harus menghapus atau menonaktifkan token tersimpan saat pengguna logout/menonaktifkan notifikasi. Pengujian CI membuktikan build dan kontrak bridge, bukan kredensial APNs produksi atau penerimaan push pada perangkat fisik.
