# Fase 456 — Pemantauan kesehatan node realtime

## Tujuan
Pemeriksaan berkala dan status terukur untuk dependency penting node realtime.

## Pemeriksaan
- Redis: probe koneksi/operasi diagnostik dari adapter.
- Presence: kemampuan membaca atau memperbarui lease node.
- Autentikasi: keterjangkauan pemeriksa sesi otoritatif.

## Perilaku
- Semua probe sehat menghasilkan status `sehat`.
- Satu atau lebih probe gagal menghasilkan `terdegradasi`.
- Kegagalan beruntun mencapai `batasGagal` menghasilkan `tidak-sehat`.
- Probe sukses memulihkan status dan mereset penghitung kegagalan.
- Pemeriksaan diserialkan; shutdown membatalkan jadwal.
- Callback status hanya dipanggil saat status/alasan berubah.

## Integrasi produksi
Bootstrap perlu menyediakan probe ringan dengan timeout di adapter jaringan. Hubungkan `saatStatus` ke metrik, log, dan health endpoint orkestrator. Validasi sesi per koneksi tetap wajib.

## Batasan
Modul ini tidak otomatis mengeluarkan node dari load balancer, memutus socket, atau menghapus sesi. Kebijakan orkestrator/deployment harus menentukan tindakan tersebut. Uji unit memakai probe dan scheduler tiruan; integrasi deployment tetap perlu diverifikasi.
