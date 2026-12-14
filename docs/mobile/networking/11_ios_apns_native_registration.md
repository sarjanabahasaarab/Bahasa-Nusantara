# Native APNs iOS — Phase 39

`NativePushManager` meminta izin notifikasi melalui `UNUserNotificationCenter`, mendaftarkan aplikasi ke remote notifications, dan menerima device token asli melalui `UIApplicationDelegate`. Token diubah menjadi representasi heksadesimal dan tidak pernah dibuat secara lokal.

## Konfigurasi deployment
- Aktifkan Push Notifications capability pada target iOS.
- Aktifkan Background Modes / Remote notifications jika aplikasi memerlukan pemrosesan push di latar belakang.
- Konfigurasikan APNs key pada provider/server pengirim; jangan menyimpan private key APNs di aplikasi.
- Build dan uji pada perangkat iOS fisik dengan provisioning profile dan entitlement yang sesuai. Simulator tidak membuktikan delivery APNs produksi.

## Batasan penting
APNs tidak menyediakan API klien untuk menghapus token dari layanan Apple. `unregisterLocally()` hanya meminta iOS berhenti menerima remote notifications untuk instalasi aplikasi tersebut. Server aplikasi tetap harus menghapus atau menonaktifkan token tersimpan saat pengguna logout/menonaktifkan notifikasi. Integrasi callback ke runtime TypeScript/WebView masih memerlukan host bridge iOS.
