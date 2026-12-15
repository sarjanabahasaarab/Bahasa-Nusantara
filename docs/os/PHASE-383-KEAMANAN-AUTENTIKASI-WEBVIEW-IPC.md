# Fase 383 — Autentikasi IPC WebView

## Perubahan
- Koneksi WebSocket IPC wajib membawa satu token sesi acak.
- Token diperiksa dengan pembanding konstan-waktu yang disediakan host.
- Host header harus menunjuk ke loopback dan port aktif.
- Origin browser dibatasi ke origin loopback yang tepat.
- Klien tanpa Origin tetap wajib membawa token sesi.
- Endpoint selain `/ipc`, token kosong, token ganda, dan host eksternal ditolak.

## Integrasi
Modul keamanan ini adalah pemeriksa murni dan harus dipanggil dari `verifyClient` WebSocket. Token wajib dibuat dengan `crypto.randomBytes` pada setiap instance server dan tidak boleh dicatat ke log atau diterbitkan melalui endpoint kesehatan.

## Batasan
Pengujian memverifikasi kebijakan pemeriksaan secara terisolasi. Pengujian integrasi pada browser/WebView desktop fisik tetap diperlukan.
