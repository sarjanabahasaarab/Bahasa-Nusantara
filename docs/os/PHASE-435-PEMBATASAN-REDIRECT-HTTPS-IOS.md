# Fase 435 — Pembatasan pengalihan HTTPS pada iOS

## Latar belakang
Fase 434 menambahkan pembatasan resolver DNS per-klien pada Android. API URLSession di iOS tidak menyediakan resolver DNS khusus per sesi melalui API publik yang setara dengan OkHttp Dns. Karena itu fase ini tidak berpura-pura mengubah DNS sistem iOS.

## Perubahan
- NativeNetworkSecurity kini juga menjadi URLSessionTaskDelegate.
- Pengalihan HTTP hanya diikuti jika URL asal dan tujuan sama-sama HTTPS dan memiliki origin yang sama (hostname serta port efektif).
- Pengalihan lintas-host ditolak agar permintaan ke layanan yang dipasangkan SPKI pin tidak diam-diam berpindah ke host lain yang tidak dipasangkan pin.
- Penurunan HTTPS ke HTTP ditolak.
- URL tujuan dengan kredensial tertanam atau port tidak valid ditolak.
- Port HTTPS eksplisit 443 diperlakukan sama dengan port default.

## Pengujian
Unit test mencakup pengalihan same-origin HTTPS, port default 443, lintas-host, downgrade ke HTTP, kredensial tertanam, dan port di luar rentang.

## Batasan
- Tidak mengubah resolver DNS iOS atau DNS privat perangkat.
- Tidak menyediakan DNS-over-HTTPS, DNSSEC, atau firewall sistem.
- Pengamanan berlaku untuk permintaan URLSession yang menggunakan `NativeNetworkSecurity.session`.
- Trafik yang memakai URLSession lain atau klien jaringan lain tidak otomatis dilindungi.
- CI iOS harus menjalankan XCTest; belum ada klaim uji pada perangkat fisik.
