# Phase 235 — ARM64 Desktop C Host ABI v1

Ditambahkan entrypoint C yang dapat diekspor oleh shared library atau dipanggil host FFI: fungsi versi ABI dan fungsi eksekusi wire batch.

Host memberikan buffer piksel miliknya, dimensi, stride, format, dan batch wire ABI v1. Entry point membangun surface sementara, memvalidasi ukuran buffer dan layout, lalu menjalankan batch melalui decoder wire C yang sama dengan native bridge.

## Keamanan dan lifecycle
- Pointer buffer dipinjam hanya selama pemanggilan sinkron; tidak disimpan.
- Tidak ada alokasi heap, thread, mutex, atau pointer global yang disimpan.
- Ukuran baris, stride, panjang buffer, format, dan ukuran wire divalidasi sebelum menulis piksel.
- Pemanggil wajib menjaga buffer tetap valid dan menserialisasi akses selama pemanggilan.

## Validasi
Workflow khusus mengompilasi C11 dengan peringatan sebagai error dan menguji buffer sintetis, padding stride, format salah, buffer terlalu kecil, wire terpotong, dan argumen output tidak valid.

## Batasan
Ini adalah ABI C native yang dapat dihubungkan dengan Node-API, JNI, atau loader shared-library. Belum ada addon Node-API/JNI, pemuatan library dari TypeScript/WebView, pemetaan framebuffer fisik, atau integrasi jalur boot. Pengujian buffer sintetis bukan bukti perangkat keras.
