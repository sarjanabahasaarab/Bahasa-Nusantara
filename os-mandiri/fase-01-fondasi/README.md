# Fase 1 — Fondasi Inti NUSANTARA OS

Fase ini membuat program fondasi yang dapat dijalankan pada lingkungan pengembangan untuk menetapkan identitas OS, memeriksa konfigurasi inti, dan mencatat aktivitas awal. Program ini **bukan kernel dan belum melakukan boot perangkat keras**.

## Prinsip arsitektur

- Kernel target dibangun mandiri; tidak menjadikan Linux, Windows, atau macOS sebagai kernel induk.
- Bahasa utama antarmuka dan konfigurasi: Indonesia (`id-ID`).
- Target arsitektur awal: x86-64 dan ARM64.
- Program fase ini memakai Node.js hanya sebagai alat pengembangan/pemeriksaan di host. Ketergantungan ini tidak menjadi ketergantungan kernel NUSANTARA OS.

## Isi program

- `src/fondasi.js`: validasi identitas dan konfigurasi, pembuatan laporan, pemuatan JSON, serta pencatatan aktivitas JSON Lines.
- `src/utama.js`: pintu masuk program pemeriksaan fondasi.
- `konfigurasi/nusantara-os.json`: identitas resmi dan parameter awal OS.
- `test/fondasi.test.js`: pengujian otomatis.

## Menjalankan

Memerlukan Node.js 22 atau lebih baru; tidak membutuhkan paket pihak ketiga.

```sh
npm test
npm run mulai
```

Program menghasilkan log di `data/aktivitas.jsonl`. Direktori data dibuat otomatis.

## Kriteria penerimaan Fase 1

1. Identitas OS dan versi dapat dimuat.
2. Konfigurasi ditolak jika versi, bahasa, arsitektur, atau klaim kemandirian tidak sesuai.
3. Laporan fondasi menampilkan status valid/tidak valid.
4. Pencatatan aktivitas menghasilkan JSONL dan menolak masukan tidak sah.
5. Seluruh tes otomatis lulus.

## Batasan yang belum diklaim

Fase ini belum menghasilkan kernel, bootloader, driver, sistem berkas, desktop, ISO, atau sistem operasi yang dapat di-boot. Pekerjaan tersebut menjadi fase berikutnya setelah fondasi ini terintegrasi dan lolos pemeriksaan.
