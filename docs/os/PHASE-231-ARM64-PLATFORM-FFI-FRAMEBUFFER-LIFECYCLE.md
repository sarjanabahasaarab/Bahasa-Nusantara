# Phase 231 — ARM64 Platform FFI Adapter dan Siklus Hidup Framebuffer

## Tujuan

Menyediakan kontrak TypeScript yang dapat diimplementasikan oleh binding FFI platform untuk memanggil ABI native Phase 230, tanpa berpura-pura bahwa runtime JavaScript/TypeScript dapat memanggil pointer C secara otomatis.

## Implementasi

- Kontrak `BindingBridgeNativeARM64` memisahkan implementasi FFI platform dari logika kompositor.
- Versi ABI diverifikasi saat adapter dibuat.
- Perintah gambar divalidasi, disalin, dibekukan, dan dibatasi maksimal 4096 per batch.
- Batch diserialisasi agar pemanggilan native tidak saling tumpang tindih.
- Lease framebuffer diperiksa sebelum setiap eksekusi.
- `tutup()` menolak pekerjaan baru dan menunggu antrean selesai.

## Kepemilikan mapping

Adapter hanya meminjam handle permukaan dan pemeriksa lease. Adapter TIDAK meng-unmap, membebaskan lease, mengubah page table, atau mengambil alih kepemilikan buffer. Pemilik mapping wajib menunggu `tutup()` selesai sebelum unmap. Jika lease tidak aktif, batch baru ditolak.

## Batas integrasi

Belum ada binding konkret untuk Node-API, JNI, Rust, atau kernel. Implementasi binding platform harus menerjemahkan objek perintah menjadi struktur ABI C yang tepat, mengelola handle native yang valid, serta memastikan lifetime dan sinkronisasi mapping. Workflow pengujian TypeScript memakai binding tiruan, bukan pemanggilan C aktual atau bukti framebuffer perangkat keras.

## Pengujian

Pengujian mencakup versi ABI, validasi handle, pixel/rectangle, batas batch, lease kedaluwarsa, penutupan adapter, dan penolakan setelah ditutup.
