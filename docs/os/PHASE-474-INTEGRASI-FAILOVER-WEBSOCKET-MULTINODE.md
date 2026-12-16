# Fase 474 — Integrasi Failover WebSocket Multi-Node

## Cakupan
Suite integrasi ini menghubungkan pengendali failover Fase 472 dan pelacak pemulihan klien Fase 473 dalam satu skenario multi-node deterministik.

## Skenario teruji
1. Pemilik ruang yang sehat tidak diganggu.
2. Node pemilik menjadi tidak sehat; pengambilalihan menunggu grace period.
3. Node pengganti memulai worker hanya setelah lease tersedia.
4. Rekonsiliasi tidak menggandakan worker lokal.
5. Klien memulihkan cursor replay kontinu pada node baru.
6. Gap jurnal memicu jalur snapshot dan cursor maju ke posisi snapshot.
7. Pengiriman ulang dengan ID sama dideduplikasi di lapisan penerapan aplikasi.
8. Penolakan otorisasi membatalkan pemulihan tanpa memajukan cursor.
9. Lease yang masih dipegang pihak lain menolak pengambilalihan; lease tidak direbut paksa.

## Menjalankan
`npm run test:realtime-failover-integration-v474`

## Batasan
Ini adalah integrasi deterministik dengan adaptor registry, lease, dan sinkronisasi yang disimulasikan. Ini bukan bukti uji Redis server nyata, pemutusan jaringan fisik, atau migrasi koneksi TCP/WebSocket aktif. Validasi lintas proses dan lintas node sungguhan tetap dilakukan pada job Redis nyata/lingkungan deployment. Deduplikasi efek bisnis harus tetap diterapkan oleh konsumen menggunakan ID pesan atau kunci idempotensi.
