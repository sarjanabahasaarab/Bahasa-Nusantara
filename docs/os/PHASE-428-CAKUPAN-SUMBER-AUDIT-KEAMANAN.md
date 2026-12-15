# Fase 428 — Cakupan Sumber Audit Keamanan

## Tujuan
Menampilkan di Pusat Keamanan domain yang sudah memiliki API audit terhubung dan domain yang belum memiliki penyedia peristiwa audit.

## Implementasi
- Pusat Keamanan membaca katalog cakupan secara terpisah dari timeline peristiwa.
- API riwayat audit paket NAS dikenali hanya jika host native versi 1 menyediakan fungsi `nas.riwayatAudit`.
- Jaringan/DNS, firewall, perubahan driver, dan layanan sistem ditandai belum tersedia karena belum ada penyedia peristiwa audit untuk domain tersebut pada kontrak host yang diperiksa.
- Status `API tersedia` hanya menyatakan metode terdaftar; bukan jaminan bahwa pembacaan berhasil, seluruh aktivitas direkam, atau audit tahan manipulasi.
- Tidak ada peristiwa sintetis yang dibuat. Kegagalan pembacaan tetap ditangani oleh adapter audit NAS yang sudah ada.

## Batasan
Fase ini tidak mengimplementasikan pencatatan perubahan DNS, firewall, driver, atau layanan sistem. Domain tersebut baru boleh berubah menjadi tersedia setelah host menyediakan sumber peristiwa yang benar-benar merekam operasi dan memiliki kontrak validasi, identitas sumber, waktu, hasil, serta penanganan kegagalan.

## Pengujian
`npm run test:security-audit-coverage-v428` memeriksa host versi cocok, versi tidak cocok, host kosong, metode audit tidak ada, daftar domain, dan keterangan status.
