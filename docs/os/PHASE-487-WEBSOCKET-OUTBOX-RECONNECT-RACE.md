# Fase 487 — Stabilitas Uji Reconnect Outbox

## Perbaikan
Uji integrasi Fase 481 sebelumnya memanggil `flush()` segera setelah `pasang()`, padahal `pasang()` sudah menjadwalkan flush otomatis. Dua permintaan yang bertumpang tindih dapat membuat pesan pending dikirim ulang dalam satu siklus pengujian. Pengujian reconnect kini menunggu flush otomatis selesai sebelum memeriksa frame.

## Cakupan
- Memastikan satu flush otomatis saat reconnect.
- Memastikan ID dan payload pesan tetap sama.
- Mempertahankan pengujian ACK final/nonfinal dan isolasi akun.

## Catatan
Pengiriman ulang dengan ID stabil setelah koneksi putus tetap merupakan perilaku yang diharapkan untuk pengiriman idempoten. Perbaikan ini menghilangkan permintaan flush ganda dari test harness, bukan mengubah semantik retry produksi.
