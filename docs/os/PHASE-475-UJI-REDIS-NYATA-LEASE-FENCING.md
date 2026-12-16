# Fase 475 — Uji Redis Nyata untuk Lease, Fencing, dan Restart

## Tujuan
Memvalidasi implementasi `LeaseKepemilikanRuangRedis` pada server Redis sungguhan, bukan mock fungsi Lua.

## Pengujian otomatis
1. Dua koneksi Redis independen berebut ruang yang sama; hanya satu yang mendapat lease.
2. Node lain tidak dapat memperbarui atau melepas lease milik node aktif.
3. Perpanjangan heartbeat mempertahankan fencing token.
4. Setelah TTL habis, node lain dapat mengambil alih dengan fencing token yang lebih tinggi.
5. Token pemilik lama tidak dapat memperbarui atau melepas lease pengganti.
6. Redis dihentikan dan dijalankan kembali dengan AOF `appendfsync always`; lease aktif dan counter fencing harus pulih.
7. Setelah lease dilepas, fencing token berikutnya harus tetap meningkat setelah restart.

## Menjalankan
`npm run test:realtime-redis-lease-live-v475`

Memerlukan `redis-server` dan paket `redis@5`. Workflow CI memasang keduanya. Port default 16475 dapat diganti melalui `NUSANTARA_REDIS_LEASE_TEST_PORT`.

## Batasan dan operasional
Uji ini menggunakan satu proses Redis dengan restart terkontrol dan AOF. Ini bukan simulasi Redis Sentinel/Cluster, failover primary-replica, split-brain, kehilangan disk, atau jaminan konsistensi lintas region. Produksi harus mengaktifkan persistensi yang sesuai, replikasi/failover terpantau, dan fencing token harus diperiksa secara atomik di penyimpanan tujuan sebelum side effect. Jangan menganggap validasi callback di worker sebagai pengganti fencing atomik pada tujuan.
