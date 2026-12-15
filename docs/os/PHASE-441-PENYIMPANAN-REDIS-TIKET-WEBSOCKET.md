# Fase 441 — Penyimpanan tiket WebSocket Redis

## Yang ditambahkan
- Adapter `PenyimpananTiketWebSocketRedis` yang kompatibel dengan klien Redis melalui fungsi eksekutor perintah.
- Penerbitan, konsumsi satu kali, dan pencabutan sesi memakai skrip Lua `EVAL`; penghapusan tiket dan pemeriksaan revokasi berjalan atomik di Redis.
- Tiket mentah tidak disimpan; kunci tiket memakai SHA-256 dari rahasia acak 256-bit.
- Metadata pencarian tiket memiliki TTL sama dengan tiket. Indeks sesi dan marker revokasi memiliki TTL maksimum tiket.
- Kunci tiket, indeks, dan revokasi memakai hash-tag sesi agar operasi Lua berada dalam satu slot Redis Cluster.
- Adapter autentikator async dapat langsung dipasang pada `KonfigurasiWebSocket.autentikator`.

## Penggunaan
Buat eksekutor yang meneruskan array perintah ke klien Redis yang dipakai aplikasi:

```ts
const penyimpanan = new PenyimpananTiketWebSocketRedis({
  jalankanRedis: (perintah) => redis.sendCommand([...perintah]),
});
const tiket = await penyimpanan.terbitkan({
  idPengguna, idSesi, cakupan: 'ws:connect',
});
const autentikator = penyimpanan.buatAutentikator('ws:connect');
```

Pastikan Redis menggunakan autentikasi, ACL minimal, TLS pada jaringan tidak tepercaya, persistence/HA sesuai kebutuhan, serta kebijakan fail-closed ketika Redis tidak tersedia. Jangan mencatat tiket atau argumen EVAL ke log.

## Batas dan catatan operasional
- Adapter ini menggunakan skrip Lua atomik pada Redis primary. Untuk Redis Cluster, semua kunci pada setiap EVAL memiliki hash-tag sesi yang sama; metadata lookup adalah perintah GET terpisah.
- Pencabutan menandai sesi dan menghapus seluruh tiket yang terdaftar di indeks sesi. Metadata lookup yang tersisa hanya berisi kunci sesi ter-hash dan kedaluwarsa otomatis.
- Backend tetap wajib memvalidasi sesi utama saat menerbitkan tiket. Pencabutan tiket WebSocket bukan pengganti pencabutan sesi autentikasi utama.
- Tidak ada server Redis nyata yang disertakan dalam pengujian otomatis ini; pengujian menggunakan eksekutor palsu untuk kontrak perintah. Uji integrasi Redis sungguhan tetap menjadi gerbang deployment.
