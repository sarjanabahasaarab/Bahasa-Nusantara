# Fase 454 — Pencabutan sesi perangkat lintas node

## Alur
1. Node yang menerima permintaan mencabut sesi autentikasi pusat.
2. Hanya setelah pencabutan pusat berhasil, node menerbitkan ID sesi ke saluran Pub/Sub bersama.
3. Setiap node berlangganan menjalankan callback pemutusan socket lokal.
4. Jika pencabutan pusat gagal, tidak ada pesan yang diterbitkan. Jika Redis gagal setelah pencabutan pusat, operasi melaporkan kegagalan; sesi pusat sudah tidak valid, dan pemantauan/reconnect tetap harus menolak sesi tersebut.

## Pemasangan per node
Buat `SaluranPencabutanSesiRedis` dengan publisher dan subscriber Redis terpisah, lalu buat jembatan:

```ts
const jembatan = buatJembatanPencabutanPerangkatLintasNode({
  saluran: saluranRedis,
  cabutSesiPusat: adaptorSesi.cabutSesi,
  putusSesiLokal: idSesi => hubWebSocket.putusSesi(idSesi),
});
const berhenti = await jembatan.mulai();
// Pengelola perangkat menggunakan cabutSesi jembatan; jangan pasang putusSesi lokal kedua kali.
```

Panggil `berhenti()` saat shutdown node. Setiap node aplikasi harus menjalankan subscription sendiri.

## Batasan operasional
Redis Pub/Sub bersifat sementara, bukan antrean tahan lama. Keamanan tetap bergantung pada validasi sesi pusat saat handshake dan saat otorisasi operasi; pesan Pub/Sub mempercepat pemutusan socket, bukan satu-satunya mekanisme pencabutan. Gunakan penyimpanan sesi pusat bersama, TLS/ACL Redis, jaringan privat, reconnect subscriber, dan metrik untuk kegagalan publish/subscription. Jika publish gagal setelah sesi pusat dihapus, koneksi yang tersisa harus tetap ditolak pada pemeriksaan autentikasi berikutnya.

## Pengujian
`npm run test:device-revocation-cluster-v454`
