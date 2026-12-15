# Fase 457 — Drain dan pengalihan node realtime

## Tujuan
Menghentikan penempatan koneksi BARU pada node yang sedang drain, tidak sehat, atau kehilangan heartbeat; arahkan koneksi baru ke node sehat dengan jumlah koneksi paling sedikit.

## Implementasi
- `PengarahKoneksiNodeRealtime` mengambil daftar node dari penyimpanan/registry yang diinjeksi.
- Node manual-drain, status selain `sehat`, heartbeat masa depan, dan heartbeat kedaluwarsa dikecualikan.
- Pemilihan memakai jumlah koneksi aktif paling sedikit dan round-robin untuk hasil seri.
- `buatPengendaliDrainNodeRealtime` menyediakan jembatan status health ke operasi penyimpanan drain.

## Keselamatan
- Tidak memutus socket yang sudah ada, tidak menghapus sesi, dan tidak memigrasikan koneksi WebSocket secara transparan.
- Koneksi aktif harus melakukan reconnect melalui protokol klien yang sudah ada dan meminta tiket autentikasi baru.
- Status sehat dapat menghapus tanda drain otomatis pada adapter; adapter penyimpanan wajib mempertahankan status drain manual/operator secara terpisah dan tidak menghapusnya.
- Bila tidak ada node siap, router gagal tertutup dan mengembalikan error; gateway harus menerjemahkannya menjadi respons sementara (misalnya 503) dan tidak mengirim ke node acak.

## Integrasi produksi yang diperlukan
Gateway perlu memanggil `pilihNode()` sebelum handshake dan menggunakan registry bersama (misalnya Redis) yang menyimpan heartbeat, status health, status drain manual, dan jumlah koneksi. Terapkan timeout pada `ambilNode`, autentikasi antar-node, serta observabilitas. Adapter registry produksi belum dibuat oleh fase ini.

## Validasi
Uji unit memakai daftar node tiruan. Uji integrasi gateway, Redis, failover multi-node, dan beban tetap diperlukan sebelum sertifikasi produksi.
