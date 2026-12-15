# Fase 2 — Arsitektur Dasar Kernel Mandiri

Fase ini menetapkan kontrak arsitektur awal kernel NUSANTARA OS agar fase implementasi kernel berikutnya mempunyai batas dan urutan kerja yang dapat diuji.

## Keputusan rancangan

- **Kernel mandiri:** tidak menggunakan Linux, Windows, atau macOS sebagai kernel induk.
- **Model awal:** monolitik-modular. Komponen inti berkomunikasi melalui kontrak internal; driver di luar kernel diutamakan bila aman dan layak.
- **Target awal:** x86-64 (`x86_64`) dan ARM64 (`aarch64`). Keduanya adalah sasaran rancangan, bukan klaim sudah berjalan pada perangkat keras.
- **Privilegi CPU:** x86-64 merencanakan ring 0/ring 3; ARM64 merencanakan EL1/EL0.
- **Bahasa sistem:** Indonesia (`id-ID`).

## Program utama

- `src/arsitektur.js`: validasi spesifikasi, pembentukan ringkasan, dan pemuatan berkas.
- `src/utama.js`: program pemeriksaan arsitektur.
- `konfigurasi/arsitektur-kernel.json`: kontrak arsitektur yang dapat ditinjau dan diubah secara terkontrol.
- `test/arsitektur.test.js`: pengujian otomatis dengan modul bawaan Node.js.

## Kontrak boot awal

1. Masuk dari bootloader.
2. Validasi informasi perangkat yang diberikan bootloader.
3. Inisialisasi konsol diagnostik.
4. Inisialisasi memori awal.
5. Serah-terima kendali ke titik masuk kernel.

Format informasi boot dan ABI bootloader masih berupa kontrak konseptual; belum ada kode assembly, bootloader, atau kernel yang dieksekusi pada fase ini.

## Lapisan sistem

Arsitektur, boot, CPU, memori, interupsi, penjadwal, perangkat, sistem berkas, dan layanan.

## Menjalankan

Memerlukan Node.js 22 atau lebih baru; tanpa dependensi pihak ketiga.

```sh
node src/utama.js
node --test test/arsitektur.test.js
```

## Batas klaim

Fase ini menghasilkan spesifikasi dan program pemeriksa arsitektur. Fase ini belum menghasilkan kernel yang dapat di-boot, belum menguji CPU fisik, dan belum menyatakan dukungan perangkat keras. Semua klaim tersebut memerlukan implementasi serta pengujian nyata.
