# Fase 401 — Kontrak bridge NAS Linux WebKitGTK

## Implementasi
- Bridge WebKitGTK Linux kini mengekspos `nusantaraNative.status()` dan objek `nusantaraNative.nas` dengan metode `pratinjauPemasangan`, `pasang`, dan `hapus`.
- Semua metode masuk melalui dispatch native dengan nama metode tetap dan pemeriksaan jumlah argumen.
- Status host melaporkan API 1 tetapi kelima kontrol keamanan wajib bernilai false.
- Semua permintaan pratinjau, pemasangan, dan penghapusan secara eksplisit ditolak oleh host. Tidak ada pemanggilan package manager, shell, atau perubahan filesystem.
- UI Fase 400 sekarang dapat membaca alasan konkret dari host Linux dan tetap mengunci kontrol NAS.
- Bridge JavaScript tetap memakai objek beku dan mekanisme permintaan/respons bertoken.

## Batasan keamanan
Fase ini hanya menghubungkan kontrak dan penolakan aman. Tidak ada dialog pemilih paket, verifikasi tanda tangan, trust store, otorisasi administrator, staging, transaksi, rollback, maupun audit pemasangan yang diaktifkan. Kelima kemampuan masih false secara sengaja. Operasi baru boleh diaktifkan setelah kontrol tersebut tersedia dan diuji di proses native.

## Pengujian
`npm run test:linux-nas-bridge-v401` memeriksa kontrak status, penolakan, allowlist metode, jumlah argumen, dan objek bridge yang dibekukan. Workflow Linux juga mengompilasi executable C dan menjalankan smoke test WebKitGTK.
