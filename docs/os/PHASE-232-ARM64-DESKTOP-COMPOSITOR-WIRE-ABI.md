# Phase 232 — ARM64 Desktop Compositor Wire ABI

## Tujuan

Menetapkan format wire lintas TypeScript/C yang stabil untuk perintah kompositor native, tanpa bergantung pada padding struct compiler atau ukuran pointer.

## Format

Setiap record berukuran tepat 24 byte dan little-endian:

| Offset | Ukuran | Field |
|---:|---:|---|
| 0 | 4 | kind: 1 pixel, 2 fill-rect |
| 4 | 4 | x: signed 32-bit |
| 8 | 4 | y: signed 32-bit |
| 12 | 4 | width: unsigned 32-bit |
| 16 | 4 | height: unsigned 32-bit |
| 20–23 | 4 | red, green, blue, alpha |

Versi wire ABI saat ini adalah 1. Maksimal 4096 record per batch.

## Implementasi

- TypeScript menserialisasi perintah ke `Uint8Array` menggunakan `DataView` little-endian.
- C mendekode setiap record tanpa melakukan cast pointer ke struct.
- Decoder memeriksa ukuran buffer secara tepat, batas batch, dan hasil eksekusi.
- Setiap record dieksekusi berurutan; hasil menyatakan prefix yang telah selesai bila terjadi kegagalan.

## Batas integrasi

Ini menyediakan kontrak buffer lintas bahasa, bukan binding FFI yang sudah berjalan. Host masih harus meneruskan alamat buffer dan handle surface yang valid melalui mekanisme FFI yang aman, menjaga lease mapping, serta memastikan sinkronisasi. Pengujian C memakai framebuffer sintetis, bukan bukti boot QEMU atau perangkat keras.

## Pengujian

Workflow khusus menjalankan uji serializer TypeScript, decoder C11 dengan `-Wall -Wextra -Werror -pedantic`, dan typecheck.
