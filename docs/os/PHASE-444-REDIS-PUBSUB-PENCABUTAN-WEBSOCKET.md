# Fase 444 — Redis Pub/Sub untuk pencabutan sesi WebSocket

## Adapter
`SaluranPencabutanSesiRedis` mengimplementasikan kontrak `SaluranPencabutanSesiWebSocket` menggunakan antarmuka klien yang kompatibel dengan node-redis v4/v5. Sediakan dua koneksi Redis terpisah: `penerbit` untuk `publish` dan `pelanggan` untuk `subscribe/unsubscribe`. Jangan gunakan koneksi subscriber untuk perintah biasa.

```ts
const saluran = new SaluranPencabutanSesiRedis({
  penerbit: klienRedisPublisher,
  pelanggan: klienRedisSubscriber,
});
await serverWebSocket.ikutiPencabutanSesi(saluran);
const penghubung = new PenghubungSesiTiketWebSocket({
  layananAutentikasi,
  penyimpananTiket: penyimpananRedis,
  siarkanPencabutanSesi: idSesi => saluran.terbitkan(idSesi),
});
```

Pesan memakai skema versi `1` pada saluran `nusantara:ws:revocation:v1`. ID sesi divalidasi, payload JSON rusak/versi tidak dikenal diabaikan, dan kegagalan publish diteruskan agar logout tidak dianggap berhasil.

## Pemulihan koneksi
Gunakan client Redis yang mendukung reconnect dan pemulihan subscription otomatis (misalnya node-redis). Buat publisher dan subscriber terpisah, pantau status koneksi/error dari client, dan panggil kembali `ikutiPencabutanSesi` jika aplikasi membuat ulang client subscriber. Adapter tidak menyimpan antrean pesan saat subscriber offline: Pub/Sub bukan log tahan lama.

## Jaminan keamanan
Pub/Sub hanya mempercepat pemutusan koneksi aktif. Pemeriksaan sesi otoritatif pada handshake tetap wajib untuk menolak koneksi ulang setelah pesan hilang. Untuk jaminan pencabutan yang konsisten saat node offline, gunakan pemeriksaan sesi utama atau tambahkan stream/outbox tahan lama pada fase berikutnya.

## Uji
Jalankan `npm run test:realtime-redis-pubsub-v444`. Pengujian memakai klien tiruan dengan kontrak node-redis; bukan server Redis sungguhan dan tidak mengklaim uji reconnect jaringan nyata.
