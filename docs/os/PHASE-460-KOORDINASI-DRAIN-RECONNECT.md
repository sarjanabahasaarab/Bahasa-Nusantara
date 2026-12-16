# Fase 460 — Koordinasi drain dan reconnect bertiket antar-node

## Alur pemeliharaan
1. `KoordinatorDrainReconnectWebSocket.mulaiDrain()` mengaktifkan drain manual melalui gateway. Admission handshake baru ditolak lebih dahulu.
2. Koordinator memilih node sehat lain melalui pengarah koneksi.
3. Setiap socket dengan profil terverifikasi (`idPengguna` dan `metadata.idSesi`) menerima event sistem `reconnect_diperlukan` yang memuat tujuan dan tiket sekali pakai.
4. Klien membuka koneksi baru ke alamat tujuan dengan subprotokol `nusantara-auth.<tiket>`. Server WebSocket sudah mengenali prefiks tersebut dan mengonsumsi tiket melalui autentikator yang dikonfigurasi.
5. Klien menutup socket lama setelah koneksi baru berhasil. Operator menunggu jumlah koneksi lama menjadi nol sebelum mematikan proses.

## Batas keamanan dan operasional
- Tiket diterbitkan lewat kontrak penyimpanan yang dapat dipenuhi `PenyimpananTiketWebSocketRedis`; gunakan Redis bersama untuk deployment multi-instance.
- Tiket dibatasi cakupan `ws:connect`, masa berlaku maksimum 120 detik, dan harus dikonsumsi sekali.
- Jangan mengirim tiket melalui log, URL, atau kanal publik. Event hanya dikirim lewat socket yang sudah terautentikasi.
- Socket aktif tidak dipindahkan secara ajaib dan tidak diputus paksa oleh koordinator.
- Jika tidak ada node tujuan, operasi gagal setelah admission ditutup (fail-closed); operator perlu memulihkan kapasitas atau membatalkan drain secara eksplisit.
- Timeout tunggu drain hanya melaporkan koneksi tersisa. Timeout tidak membuka admission dan tidak memutus koneksi.
- Endpoint pemeliharaan dan `bukaPenerimaan()` wajib dilindungi autentikasi serta otorisasi operator.
