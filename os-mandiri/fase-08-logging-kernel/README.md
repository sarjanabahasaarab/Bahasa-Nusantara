# Phase 8 — Sistem Logging Kernel dan Diagnostik Perangkat

## Tujuan
Menyediakan pencatat aktivitas terpusat berbahasa Indonesia sebagai fondasi diagnostik NUSANTARA OS, konsisten dengan kontrak memori (Fase 5), interupsi (Fase 6), dan kesalahan/panic (Fase 7).

## Fitur
- Lima tingkat: DEBUG, INFO, WARNING, ERROR, FATAL.
- Kategori komponen CPU, memori, interupsi, perangkat, kernel, berkas, dan layanan.
- Metadata waktu, kode event, CPU/proses opsional, serta konteks.
- Buffer melingkar berkapasitas terbatas, filter, pencarian teks, statistik, dan pembersihan.
- Diagnostik perangkat dengan status siap/peringatan/gagal.
- Jembatan ke penangan kesalahan Fase 7. Event FATAL direkam sebelum hasil panic dikembalikan.
- Validasi masukan dan konfigurasi JSON.

## Menjalankan
Memerlukan Node.js 22 atau lebih baru.

```sh
node os-mandiri/fase-08-logging-kernel/src/utama.js
node --test os-mandiri/fase-08-logging-kernel/test/logging.test.js
```

## Status dan batas
Implementasi saat ini adalah kontrak, modul JavaScript, dan simulasi ruang pengguna. Belum terhubung ke konsol serial/UART, penangan interupsi hardware, driver nyata, scheduler, buffer kernel yang aman terhadap konkurensi, atau penyimpanan persisten. Waktu dan ID CPU/proses berasal dari pemanggil, bukan dibaca langsung dari perangkat keras. Panic Fase 7 tetap berupa simulasi kebijakan, bukan penghentian CPU fisik.
