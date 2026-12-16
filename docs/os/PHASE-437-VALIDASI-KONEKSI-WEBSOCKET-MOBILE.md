# Fase 437 — Validasi koneksi WebSocket nyata

## Temuan audit
Klien `KlienWebSocketMobile` sebelumnya menganggap host berakhiran `.internal`, `.test`, atau mengandung `mock` sudah tersambung. Kode tersebut mengubah status menjadi `terbuka` dan menjalankan heartbeat tanpa membuat objek WebSocket. Jika runtime tidak menyediakan WebSocket, klien juga sebelumnya melaporkan status terbuka.

Ini membuat status koneksi dan keberhasilan pengiriman tidak merepresentasikan koneksi jaringan yang benar-benar ada.

## Perubahan
- Hapus jalur simulasi host `.internal`, `.test`, dan `mock` dari implementasi produksi.
- Status `terbuka` hanya ditetapkan setelah callback `onopen` dari objek WebSocket.
- Jika runtime tidak menyediakan WebSocket, status tetap `terputus`; tidak ada heartbeat palsu.
- Callback `onerror` menghentikan heartbeat.
- Pengujian memakai WebSocket palsu yang dikendalikan eksplisit, sehingga tidak membutuhkan server eksternal.
- Tambahkan kasus ketika runtime tidak memiliki implementasi WebSocket.
- Tambahkan skrip `npm run test:mobile-websocket-v437`.

## Batas cakupan
Perubahan ini memastikan status koneksi merefleksikan socket aktual, tetapi belum menambahkan certificate pinning pada WebSocket browser/native, kebijakan DNS, pembatasan ukuran pesan, atau autentikasi protokol aplikasi. Implementasi WebSocket di browser/React Native/host native tetap mengikuti kemampuan runtime masing-masing.
