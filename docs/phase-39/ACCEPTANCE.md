# Kriteria Penerimaan Phase 39 — Mobile Networking & Cloud Services

## Matriks Kriteria
1. **Klien REST API, prioritas, backoff retry, idempotency & pembatalan `AbortSignal`**: TERPENUHI (`KlienAPIMobile` + `ManajerPermintaanMobile` diuji pada loopback HTTP nyata & port mati).
2. **Autentikasi JWT/OAuth 2.0 PKCE S256 terintegrasi penyimpanan terenkripsi**: TERPENUHI (`KlienAutentikasiMobile` + `PenyimpananAmanMobile` AES-256-GCM).
3. **Antrean offline persisten atomik & mesin sinkronisasi konflik 409 LWW**: TERPENUHI (`PengelolaOperasiOffline` + `MesinSinkronisasiMobile`).
4. **Cloud storage (termasuk jalur sinkron `.nusantara`), WebSocket `ws`/`wss`, Push & Background API**: TERPENUHI (40/40 uji + 4 demo `.nusantara` lulus).
5. **Kontrol keamanan jaringan & TLS HTTPS X.509 lokal (CA, expired cert, SAN mismatch, drop/retry)**: TERPENUHI (Uji `18.1`–`19.2`).
6. **Validasi layanan eksternal Supabase/Firebase/S3 nyata, gateway FCM/APNs, & OS TLS pinning di perangkat fisik**: BELUM DIVERIFIKASI (lingkungan kontainer offline/tanpa perangkat Android/iOS maupun kredensial produksi).

## Status Akhir Fase
**`PARTIAL`** — Klien jaringan, integrasi loopback HTTP/HTTPS TLS X.509/WebSocket TCP, keamanan protokol & traversal, serta 48/48 pengujian terotomatisasi lulus pada CI terbaru. Adaptor S3 telah memiliki penandatanganan AWS Signature Version 4 dan diuji melalui fetch mock; endpoint produksi belum diverifikasi. Integrasi layanan cloud publik, konfigurasi Firebase deployment, pengujian FCM end-to-end, bridge APNs iOS, certificate pinning native, dan perangkat fisik tetap `BELUM DIVERIFIKASI`.


## Kontrak Native Push
- Runtime TypeScript memiliki kontrak pendaftaran dan pencabutan push yang eksplisit.
- Android kini memiliki bridge Java ke Firebase Cloud Messaging (`NusantaraPushBridge`) untuk meminta dan mencabut token asli; Firebase harus dikonfigurasi pada deployment host.
- Adapter TypeScript belum terhubung otomatis ke callback bridge Android.
- iOS masih belum memiliki bridge APNs native.
- Uji gateway FCM/APNs produksi dan perangkat fisik tetap menjadi syarat sertifikasi penuh.
