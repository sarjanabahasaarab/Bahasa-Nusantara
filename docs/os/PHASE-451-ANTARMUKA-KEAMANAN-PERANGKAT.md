# Fase 451 — Antarmuka Pengelolaan Perangkat di Pengaturan Keamanan

## Cakupan
- Daftar perangkat dan sesi akun melalui `GET /api/akun/keamanan/perangkat`.
- Tampilkan nama, platform, versi aplikasi, waktu pendaftaran, aktivitas terakhir, dan penanda perangkat saat ini.
- Cabut satu perangkat melalui `DELETE /api/akun/keamanan/perangkat/:idPerangkat`.
- Cabut seluruh perangkat lain melalui `POST /api/akun/keamanan/perangkat/cabut-lainnya`.
- Konfirmasi sebelum tindakan, status memuat/kosong/gagal, dan pemuatan ulang setelah server mengonfirmasi.
- ID pengguna dan ID sesi internal tidak pernah ditampilkan.

## Keamanan klien
Mutasi hanya dikirim jika meta `<meta name="csrf-token" content="…">` tersedia. Permintaan menggunakan kredensial same-origin dan tajuk `X-CSRF-Token`. Server tetap wajib memverifikasi sesi serta CSRF melalui callback otoritatif Fase 450. Ketiadaan token, kegagalan jaringan, respons 401/403/503, dan respons tidak valid diperlakukan sebagai kegagalan; antarmuka tidak mengklaim pencabutan berhasil.

## Batas integrasi
Panel menggunakan endpoint yang sudah disediakan Fase 450. Agar mutasi aktif pada aplikasi produksi, bootstrap autentikasi web harus menerbitkan meta token CSRF yang sesuai dengan kebijakan server. Tanpa token, kontrol gagal tertutup dan menampilkan petunjuk muat ulang. UI ini tidak menggantikan autentikasi atau otorisasi server.

## Pengujian
`npm run test:account-device-settings-v451`
