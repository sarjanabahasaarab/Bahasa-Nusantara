# Fase 436 — Kebijakan redirect aman pada klien REST Mobile

## Latar belakang
Fase 434 membatasi resolusi DNS pada klien OkHttp Android, sedangkan Fase 435 membatasi redirect pada URLSession iOS. Audit menemukan jalur REST lintas-platform `KlienAPIMobile` masih memakai Fetch API tanpa kebijakan redirect eksplisit. Fetch secara default mengikuti redirect otomatis.

## Perubahan
- `KlienAPIMobile.eksekusiFetch` sekarang menetapkan `redirect: 'error'`.
- Semua redirect otomatis ditolak oleh Fetch API; permintaan tidak berpindah ke origin atau URL tujuan lain tanpa keputusan aplikasi.
- Kebijakan berlaku pada seluruh metode REST yang melalui klien ini.
- Pengujian mengintersep Fetch dan memastikan opsi `redirect` bernilai `error`, lalu memulihkan implementasi Fetch asli melalui `finally`.

## Dampak dan kompatibilitas
- API yang merespons dengan redirect (termasuk redirect same-origin) akan menghasilkan galat koneksi, bukan diikuti otomatis.
- Aplikasi harus menggunakan URL API final/canonical secara langsung.
- Kebijakan ini tidak menggantikan TLS, SPKI pinning, DNSSEC, atau firewall.
- Ini berlaku untuk jalur `KlienAPIMobile`; tidak otomatis melindungi semua pemanggilan Fetch, XMLHttpRequest, WebSocket, atau trafik native lain di aplikasi.

## Verifikasi
Pengujian fase 39 ditambah satu kasus regresi. CI harus menjalankan pemeriksaan tipe dan suite mobile networking; belum ada klaim perangkat fisik.
