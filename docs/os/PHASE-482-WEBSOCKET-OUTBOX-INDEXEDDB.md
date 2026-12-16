# Fase 482 — Penyimpanan Outbox WebSocket Browser dengan IndexedDB

## Tujuan
Menyediakan adaptor browser nyata untuk kontrak `PenyimpananPesanTertundaWebSocket` dari Fase 480. Record tersimpan di IndexedDB sehingga antrean tetap tersedia setelah reload atau tab ditutup secara normal.

## Implementasi
- Basis data `nusantara-realtime`, object store `websocket-outbox`.
- Kunci gabungan `identitasPengguna + idPesan` mencegah tabrakan ID antar akun.
- Indeks akun untuk mengambil hanya antrean milik identitas aktif.
- Operasi tulis/hapus memakai transaksi IndexedDB.
- `tutup()` melepas koneksi dan `onversionchange` menutup koneksi lama agar upgrade tidak tertahan.
- Nama basis data, versi, object store, dan `IDBFactory` dapat diinjeksi oleh host.

## Integrasi host
Buat satu instance `PenyimpananOutboxIndexedDB` per konteks aplikasi browser dan berikan ke `KotakKeluarPesanWebSocket`. Saat logout, lepas transport dan pastikan identitas sesi berikutnya berbeda. Host harus memanggil `tutup()` saat lifecycle aplikasi berakhir.

## Batasan
Fase ini menyediakan adaptor browser. IndexedDB bukan adaptor native Android/Desktop dan tidak menjamin fsync fisik pada perangkat. Adaptor Android dan Desktop native perlu fase terpisah. Pengiriman tetap bersifat at-least-once; server wajib mempertahankan deduplikasi berdasarkan ID pesan.

## Pengujian
`npm run test:realtime-websocket-outbox-indexeddb-v482` menguji validasi kontrak dan penolakan input invalid. Uji integrasi IndexedDB sesungguhnya perlu dijalankan di browser nyata/runner browser.
