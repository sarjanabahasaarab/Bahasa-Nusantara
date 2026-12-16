# Panel Status Keamanan Perangkat di Pengaturan — Fase 425

Status: **panel UI tersedia untuk host Android; browser/host tanpa bridge menampilkan status tidak tersedia**.

## Perubahan

- Menambahkan pembaca TypeScript yang memvalidasi kontrak JSON `NusantaraNASBridge.bacaStatusKeamananPerangkat()`.
- Menambahkan panel berbahasa Indonesia pada Pengaturan → Keamanan & Privasi → Pusat keamanan.
- Menampilkan status StrongBox, pembacaan counter, status provider, generasi yang teramati, dan status anti-rollback.
- Menyegarkan laporan melalui tombol Periksa ulang.
- Menambahkan pengujian kontrak untuk host tidak tersedia, JSON rusak, counter unavailable, read sukses, nilai bertentangan, dan exception.

## Aturan fail-closed

UI hanya menerima `antiRollbackReady=false`. Respons yang mengklaim true atau menyajikan generasi yang tidak konsisten ditolak. Tanpa bridge Android, UI tidak mengarang status perangkat. Panel tidak menyediakan tombol yang mengubah konfigurasi atau memberi otorisasi instalasi.

## Batasan

Bridge Android saat ini menggunakan `UnavailableRootGenerationCounter`; karena itu counter nyata belum tersedia. StrongBox yang diiklankan Android bukan bukti counter monotonik. Panel ini bukan sertifikasi hardware, audit keamanan lengkap, antivirus, firewall, ataupun pengganti konfirmasi administrator.
