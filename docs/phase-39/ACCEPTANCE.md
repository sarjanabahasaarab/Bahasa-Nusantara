# Kriteria Penerimaan Phase 39 — Mobile Networking & Cloud Services

## Matriks Kriteria
1. **Klien REST API, prioritas, backoff retry, idempotency & pembatalan `AbortSignal`**: TERPENUHI (`KlienAPIMobile` + `ManajerPermintaanMobile` diuji pada loopback HTTP nyata & port mati).
2. **Autentikasi JWT/OAuth 2.0 PKCE S256 terintegrasi penyimpanan terenkripsi**: TERPENUHI (`KlienAutentikasiMobile` + `PenyimpananAmanMobile` AES-256-GCM).
3. **Antrean offline persisten atomik & mesin sinkronisasi konflik 409 LWW**: TERPENUHI (`PengelolaOperasiOffline` + `MesinSinkronisasiMobile`).
4. **Cloud storage, WebSocket, push dan background API**: KONTRAK RUNTIME TERPENUHI; S3 SigV4, Android FCM bridge dan iOS APNs bridge tersedia dengan pengujian kontrak.
5. **Kontrol keamanan jaringan & TLS HTTPS X.509 lokal**: TERPENUHI pada pengujian otomatis yang tersedia.
6. **Validasi layanan eksternal Supabase/Firebase/S3 nyata, gateway FCM/APNs produksi, serta OS TLS pinning pada perangkat fisik**: BELUM DIVERIFIKASI.

## Status Fase
**`PARTIAL`** — Kontrak klien jaringan, autentikasi, antrean offline, WebSocket, keamanan protokol, S3 SigV4, dan adapter push native telah diimplementasikan. Pengujian S3 masih menggunakan fetch mock; endpoint produksi belum diverifikasi. Android FCM bridge dan adapter TypeScript tersedia. iOS APNs manager, WKWebView bridge, dan adapter TypeScript tersedia pada PR #911 yang menunggu pemeriksaan CI. Firebase/APNs produksi, kredensial deployment, server-side token revocation APNs, certificate pinning native, dan perangkat fisik tetap belum diverifikasi.

## Kontrak Native Push
- Runtime TypeScript memiliki kontrak pendaftaran push dan callback asynchronous.
- Android Java bridge meminta token FCM asli dan adapter TypeScript memvalidasi provider, token, timeout, dan galat.
- iOS menggunakan `NativePushManager`, `WKScriptMessageHandler`, dan adapter TypeScript untuk meneruskan token APNs asli ke runtime.
- Pencabutan token APNs pada server harus dilakukan oleh backend; aplikasi iOS hanya dapat meminta unregister lokal.
- Uji gateway produksi, kredensial provisioning, dan perangkat fisik tetap menjadi syarat sertifikasi penuh.
