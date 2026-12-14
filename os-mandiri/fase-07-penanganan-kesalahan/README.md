# Fase 7 — Sistem Penanganan Kesalahan dan Panic Kernel

Fase ini membangun model diagnostik kernel yang konsisten dengan Fase 5 (kesalahan memori) dan Fase 6 (interupsi/pengecualian CPU).

## Isi
- `konfigurasi/kesalahan.json`: tingkat keparahan, kategori, kapasitas log, dan kebijakan panic.
- `src/kesalahan.js`: validator catatan, pencatat berbatas kapasitas, pencarian/statistik, kebijakan tindakan, panic satu kali, dan pengarah penanganan.
- `src/utama.js`: demonstrasi peringatan, kesalahan CPU, dan kondisi fatal.
- `test/kesalahan.test.js`: 40 pengujian otomatis.
- `.github/workflows/nusantara-os-phase7.yml`: CI khusus Fase 7.

## Menjalankan
Memerlukan Node.js 20 atau lebih baru.

    node os-mandiri/fase-07-penanganan-kesalahan/src/utama.js
    node --test os-mandiri/fase-07-penanganan-kesalahan/test/kesalahan.test.js

## Batas implementasi
Ini kontrak, validator, dan simulasi ruang pengguna. Belum ada panic handler kernel yang menghentikan CPU, stack trace dari register nyata, serial console kernel, penyimpanan log persisten, crash dump, atau pemulihan perangkat keras. Fase lanjutan perlu menghubungkan modul ini ke exception entry, allocator, driver konsol, dan mekanisme boot kernel.
