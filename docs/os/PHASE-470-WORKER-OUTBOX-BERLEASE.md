# Fase 470 — Worker Outbox Berbasis Lease

## Integrasi
`WorkerOutboxBerleaseRealtime` menggabungkan primitive lease Fase 469 dengan relay Fase 467:
- akuisisi lease sebelum worker dimulai;
- menolak start jika ruang sudah dimiliki node lain;
- inisialisasi consumer group dan pemeriksaan token sebelum memproses batch;
- heartbeat perpanjangan lease pada interval TTL/3;
- menghentikan loop ketika renewal atau pemeriksaan kepemilikan gagal;
- melepaskan lease saat penghentian normal;
- callback `validasiFencing` untuk memeriksa token pada adapter tujuan.

## Jaminan dan batas
Worker berhenti ketika kehilangan lease, tetapi proses Redis/network yang sedang berjalan mungkin tidak dapat dibatalkan. Karena itu, pemeriksaan lease sebelum operasi bukan perlindungan cukup terhadap race. Adapter tujuan wajib menerapkan fencing token secara atomik bersama side effect yang dilindungi. Pub/Sub relay sendiri belum menyimpan high-water fencing token; callback harus menghubungkan sistem tujuan yang mendukung fencing.

Heartbeat memerlukan jeda yang dapat dibatalkan. TTL dan interval perlu disesuaikan dengan latensi Redis dan jeda event-loop. Saat Redis tidak dapat dihubungi, worker memilih berhenti (fail closed), bukan terus memproses.

## Pengujian
`npm run test:realtime-outbox-leased-v470`.
