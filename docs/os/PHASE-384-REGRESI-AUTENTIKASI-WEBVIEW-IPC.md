# Fase 384 — Regresi autentikasi WebView IPC

## Tujuan
Menyelaraskan pengujian integrasi GUI fase 36 dengan autentikasi token sesi yang diwajibkan fase 383.

## Perubahan
- Pengujian WebSocket mengambil URL koneksi dari HTML yang benar-benar disajikan server.
- Pengujian memastikan URL IPC memuat token sesi 256-bit dalam format heksadesimal.
- Pengujian memastikan endpoint `/health` tidak membocorkan token sesi.
- Uji CSWSH mengirim token yang sah bersama Origin berbahaya sehingga penolakan membuktikan validasi Origin, bukan sekadar kegagalan token.
- Klien WebSocket sah menggunakan URL bertoken yang sama dengan yang diberikan renderer.

## Batas verifikasi
Perubahan ini memperbaiki cakupan pengujian otomatis. Keberhasilan uji pada runner CI tidak menggantikan verifikasi WebView pada desktop fisik Windows, Linux, dan macOS.
