# Fase 359 — Pengelolaan Kunci Arsip Audit dari Pengaturan

## Hasil
- Memperbaiki dua kegagalan TypeScript yang ditemukan pada CI setelah Fase 358 digabung: tipe dependensi host lifecycle dan assertion async pada pengujian platform.
- Menambahkan adapter renderer untuk membaca status kunci, membuat kunci baru, dan mengaktifkan kembali kunci historis.
- Menambahkan panel **Kunci enkripsi arsip audit** pada Pengaturan → Keamanan & Privasi → Pusat Keamanan.
- Panel menampilkan ID kunci aktif saja. Material AES-256 tidak pernah diteruskan ke renderer.
- Pembuatan kunci dan aktivasi ulang meminta konfirmasi pengguna. Host tetap wajib memeriksa otorisasi administrator.
- Tidak ada fungsi penghapusan kunci historis.

## Kontrak dan keamanan
Renderer hanya memanggil tiga operasi host API v1:
- `statusSiklusKunciArsipAudit()`
- `buatKunciArsipAudit()`
- `aktifkanKunciArsipAudit({ id })`

ID divalidasi di sisi renderer dan diperiksa ulang oleh host. Tanpa binding native atau izin administrator, operasi gagal tertutup. Kunci tetap berada di penyimpanan rahasia OS.

## Batasan
Binding konkret executable host untuk Linux Secret Service, Windows Credential Manager, dan macOS Keychain masih harus disediakan dan diuji pada OS nyata. Pengujian otomatis menggunakan host tiruan; belum merupakan sertifikasi integrasi native. Pemulihan arsip tetap memerlukan kunci historis yang cocok.
