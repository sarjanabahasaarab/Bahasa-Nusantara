# Fase 3 — Kontrak Boot dan Antarmuka Kernel

Fase ini memformalkan kesepakatan antara bootloader dan titik masuk kernel NUSANTARA OS. Fokusnya adalah struktur metadata, urutan serah-terima, register masuk per arsitektur, batas memori, dan validasi rentang.

## Hasil fase
- Kontrak versi 0.1.0 untuk x86-64 dan ARM64.
- Enam tahap boot yang berurutan.
- Metadata wajib: versi kontrak, arsitektur, peta memori, alamat kernel, dan ukuran kernel.
- Aturan penyelarasan alamat, stack, register informasi boot, dan status interupsi saat serah-kendali.
- Validator kontrak dan informasi boot, beserta pengujian otomatis.

## Menjalankan
Memerlukan Node.js 22 atau lebih baru, tanpa dependensi pihak ketiga.

```sh
node src/utama.js
node --test test/boot.test.js
```

## Batas implementasi
Ini belum merupakan bootloader, format biner boot final, kode assembly, atau kernel yang dapat dijalankan. Register masuk dan aturan serah-kendali merupakan kontrak rancangan yang harus diwujudkan dan diuji pada fase implementasi boot/kernel berikutnya. Peta memori divalidasi secara struktural; belum membaca peta memori dari firmware/perangkat nyata.