# Fase 466 — Adaptor Redis Pub/Sub lintas-node

## Tujuan
Menyediakan adaptor Redis Pub/Sub untuk mengirim notifikasi pesan ruang ke node WebSocket lain dan memasang subscription live yang kompatibel dengan `KoordinatorSinkronisasiSnapshotRealtime`.

## Kontrak
- Publisher dan subscriber menggunakan koneksi Redis terpisah.
- Saluran ruang memakai SHA-256 dari nama ruang sehingga nama ruang tidak terekspos pada nama channel.
- Envelope pesan berversi (`versi: 1`, `jenis: pesan-ruang`) dan divalidasi sebelum diteruskan.
- Subscription harus berhasil terlebih dahulu, kemudian adaptor membaca watermark sequence terbaru dari jurnal.
- Callback menerima event setelah subscription aktif; koordinator menahan event tersebut selama replay/snapshot.
- Unsubscribe idempoten dan dipanggil jika pembacaan watermark gagal.

## Urutan penerbitan wajib
1. Simpan pesan ke `JurnalReplayPesanRealtimeRedis`.
2. Setelah append berhasil, terbitkan pesan yang sama melalui `BusRuangRealtimeRedis.terbitkan`.
3. Jika publish gagal, jangan hapus pesan dari jurnal. Catat kegagalan dan jadwalkan rekonsiliasi/replay.
4. Node penerima menggunakan adaptor `langgani` sebagai subscription live dan jurnal sebagai sumber replay.

## Batasan penting
Redis Pub/Sub adalah transport notifikasi *at-most-once*, bukan penyimpanan durable. Pesan yang terlewat saat node terputus harus dipulihkan dari jurnal replay; adaptor ini tidak mengklaim menjamin pengiriman persisten sendiri. Watermark dibaca setelah subscription aktif untuk menghindari celah antara pemasangan subscription dan replay. Operasional produksi tetap memerlukan reconnect/re-subscribe dan rekonsiliasi cursor setelah Redis kembali siap.

## Pengujian
Jalankan `npm run test:realtime-room-bus-v466`. Tes memeriksa publish, validasi envelope, pembatasan ruang, penerimaan event, penolakan event ruang lain, dan pembersihan subscription.
