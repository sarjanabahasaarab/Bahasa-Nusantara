# Fase 480 — Kotak keluar pesan WebSocket di sisi klien

## Perubahan

- Menambahkan `KotakKeluarPesanWebSocket` untuk membuat satu ID stabil per tindakan pengguna.
- Pesan disimpan sebelum transport mengirimkannya. Keberhasilan pemanggilan `send` tidak dianggap sebagai pengakuan server.
- Setelah reconnect atau pemuatan ulang aplikasi, klien dapat membaca ulang antrean tertunda dari adapter penyimpanan dan mengirim pesan dengan `idPesan` yang sama.
- ACK `diterima` dan `duplikat` menghapus item yang cocok. Status `sedang_diproses` dan `hasil_tidak_dapat_dikonfirmasi` mempertahankan item agar dapat dicoba ulang.
- ACK dengan ID yang tidak dikenal atau identitas pengguna yang berbeda tidak dapat menghapus item.
- Kontrak penyimpanan memisahkan data berdasarkan identitas pengguna.

## Integrasi platform

Modul ini sengaja menerima `PenyimpananPesanTertundaWebSocket` sebagai adapter. Aplikasi browser, Android, dan desktop harus memasang implementasi persisten masing-masing (misalnya IndexedDB, penyimpanan aplikasi Android, atau database lokal desktop). Adapter memori hanya cocok untuk pengujian dan tidak menjamin pemulihan setelah proses dimulai ulang.

## Batas jaminan

- Adapter produksi wajib menyimpan `simpan` dan `daftar` secara tahan-restart serta mengisolasi identitas pengguna.
- Klien harus menghapus atau menangguhkan antrean ketika sesi pengguna berakhir; jangan pernah mengirim antrean milik akun sebelumnya pada sesi akun baru.
- Pesan dengan status belum pasti dipertahankan dan dikirim ulang dengan ID sama. Handler server tetap wajib idempoten terhadap efek samping eksternal.
- Modul ini tidak mengimplementasikan penyimpanan IndexedDB/Android/native secara langsung dan tidak mengklaim exactly-once global.

## Pengujian

`npm run test:realtime-websocket-client-outbox-v480` menguji pemulihan setelah reload simulasi, ID stabil saat retry, ACK diterima/duplikat, status belum final, kegagalan transport, dan isolasi identitas pengguna.
