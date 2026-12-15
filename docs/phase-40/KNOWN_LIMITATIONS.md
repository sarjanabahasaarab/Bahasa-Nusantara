# Keterbatasan yang Diketahui Phase 40 — Mobile Application Distribution

1. **Artefak APK/AAB Standalone vs Biner Native Gradle/AAPT2**:
   - Karena `ANDROID_HOME`, `javac`, `gradle`, `aapt2`, dan `d8` tidak terpasang pada host Linux uji, `APKBuilder` dan `AABBuilder` menghasilkan arsip PKZIP standar berisi `AndroidManifest.xml`, metadata NUSANTARA, dan deskriptor penandatanganan. Paket tersebut valid secara struktur PKZIP/CRC-32 namun belum memuat `classes.dex` terkompilasi atau sumber daya AAPT2 biner native Android.
2. **Ekspor `.ipa` Apple iOS Membutuhkan macOS + Xcode**:
   - Di host non-macOS (`linux`), `ArchiveManager` mempersiapkan struktur direktori `.xcarchive` (`Info.plist`) dan `ExportOptions.plist`, sementara kompilasi Mach-O ARM64 dan penandatanganan CMS Apple resmi hanya dapat dilakukan di macOS melalui `xcodebuild`.
3. **Aset Branding Mobile**:
   - Konfigurasi default kini menunjuk ke aset branding yang benar-benar tersedia di repositori: `assets/branding/nusantara-os-icon.jpg` dan `assets/branding/nusantara-os-logo.svg`. Proyek turunan tetap harus menyediakan ikon dan splash miliknya sendiri; `AssetValidator` melaporkan berkas yang hilang tanpa mengarang dimensi piksel.


4. **Verifikasi Android Keystore & Apple Provisioning Profile (hardening Phase 40):** alias Android tidak dianggap terverifikasi tanpa pembacaan sertifikat oleh `keytool`; fingerprint sintetis dihapus. Apple provisioning profile hanya diverifikasi di macOS melalui `security cms -D`; host lain melaporkan `NOT_VERIFIED` dan file biasa/tiruan ditolak. Pengujian CMS nyata tetap membutuhkan profil sah dari akun Apple Developer.
