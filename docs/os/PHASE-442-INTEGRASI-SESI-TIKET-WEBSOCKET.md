# Fase 442 — Integrasi siklus hidup sesi dengan tiket WebSocket

## Tujuan
Mengikat penerbitan tiket WebSocket pada sesi autentikasi aktif, serta menyelaraskan logout dan rotasi sesi dengan pencabutan tiket dan pemutusan koneksi.

## Komponen
- `PenghubungSesiTiketWebSocket` memverifikasi token melalui `LayananAutentikasi.validasiSesi`.
- ID pengguna berasal dari repositori pengguna; ID sesi berasal dari rekaman sesi tervalidasi. Klien tidak menentukan identitas tiket.
- Akun nonaktif tidak dapat memperoleh tiket.
- Logout dan rotasi mencabut tiket sesi lama lalu meminta callback pemutusan koneksi.
- Jika penyimpanan pencabutan gagal, logout/rotasi tidak dilanjutkan. Pemanggil harus menangani kegagalan dan percobaan ulang.

## Penggunaan
```ts
const penghubung = new PenghubungSesiTiketWebSocket({
  layananAutentikasi,
  penyimpananTiket: penyimpananRedis,
  putusKoneksiSesi: idSesi => serverWebSocket.putusSesi(idSesi),
});
const tiket = await penghubung.terbitkan(tokenSesi);
await penghubung.logout(tokenSesi, respons);
```

Gunakan penyimpanan Redis Fase 441 untuk deployment multi-instance. Callback pemutusan koneksi hanya menjangkau koneksi pada instance lokal. Penyebaran pencabutan ke semua instance (misalnya Pub/Sub) dan validasi sesi utama pada handshake tetap diperlukan sebelum deployment multi-instance.

## Pengujian dan batas
Jalankan `npm run test:realtime-session-bridge-v442`. Pengujian memakai SQLite in-memory dan penyimpanan tiket in-memory. Integrasi Redis nyata, Pub/Sub lintas instance, dan uji beban belum disertifikasi.
