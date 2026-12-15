# Phase 9 — Sistem Sinkronisasi dan Komunikasi Antarbagian Kernel

## Tujuan
Menyediakan kontrak komunikasi dan sinkronisasi antarmodul NUSANTARA OS, terhubung dengan logging Fase 8 dan fondasi CPU, memori, serta interupsi fase sebelumnya.

## Fitur
- Bus pesan antarkomponen dengan validasi pengirim, penerima, kanal, jenis, dan muatan.
- Langganan kanal, antrean FIFO berbatas kapasitas, penerimaan pesan, dan statistik.
- Mutex dengan pemilik, antrean tunggu FIFO, dan penyerahan kepemilikan.
- Semaphore penghitung untuk membatasi akses sejumlah sumber daya.
- Penghalang/barrier untuk menyelaraskan kelompok peserta per generasi.
- Pengelola sumber daya bersama berbasis mutex.
- Pencatatan pengiriman pesan ke logger Fase 8.

## Menjalankan
Memerlukan Node.js 22 atau lebih baru.

```sh
node os-mandiri/fase-09-sinkronisasi-kernel/src/utama.js
node --test os-mandiri/fase-09-sinkronisasi-kernel/test/sinkronisasi.test.js
```

## Batas implementasi
Ini adalah kontrak dan simulasi ruang pengguna. Mutex, semaphore, dan barrier belum menggunakan instruksi atomik CPU, spinlock, scheduler thread kernel, pengaturan interrupt masking, memory ordering hardware, atau uji SMP nyata. Bus pesan belum menjadi IPC kernel lintas proses yang terisolasi. Antrean dan kepemilikan berjalan dalam satu lingkungan JavaScript, bukan mekanisme konkurensi hardware.
