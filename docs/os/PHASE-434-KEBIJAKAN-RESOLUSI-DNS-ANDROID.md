# Fase 434 — Kebijakan resolusi DNS untuk klien jaringan Android

## Tujuan
Memperkuat resolver DNS pada klien OkHttp yang secara eksplisit dibuat melalui `NativeNetworkSecurity`. Sebelumnya kelas ini menerapkan TLS SPKI pinning, tetapi masih memakai resolver DNS default tanpa pembatasan hostname pada level klien.

## Perubahan
- Klien tetap memverifikasi rantai TLS platform dan hostname melalui OkHttp, serta menerapkan SPKI SHA-256 pin.
- Resolver DNS klien hanya meneruskan pencarian untuk hostname persis yang dikonfigurasi bersama pin.
- Nama domain dinormalisasi dengan IDN/ASCII dan huruf kecil sebelum dibandingkan.
- Pencarian hostname lain ditolak sebelum mencapai resolver delegasi.
- Hasil resolver kosong ditolak sebagai kegagalan resolusi.
- Tersedia overload untuk resolver tepercaya yang disediakan host dan untuk pengujian deterministik. Default tetap memakai `Dns.SYSTEM`.

## Pengujian
Unit test Android memeriksa resolver default tersedia, hostname yang cocok, hostname lain ditolak tanpa memanggil resolver, hasil kosong ditolak, pin tidak valid ditolak, dan resolver null ditolak.

## Batasan penting
- Ini kebijakan DNS per-klien OkHttp, bukan pengaturan DNS privat Android secara global.
- Hanya permintaan yang benar-benar memakai klien hasil `createPinnedClient` yang mendapat perlindungan ini.
- Ini bukan DNS-over-HTTPS, bukan DNSSEC, bukan firewall perangkat, dan tidak mengubah konfigurasi Wi-Fi/Private DNS sistem.
- MainActivity dan seluruh permintaan jaringan aplikasi belum otomatis dialihkan ke klien ini.
- Belum ada jurnal audit DNS persisten pada Android. Integrasi tersebut memerlukan jalur penyimpanan native yang sesuai.
- Unit test JVM bukan sertifikasi perangkat Android fisik.
