# Phase 233 — ARM64 Native Wire FFI Transport

## Tujuan

Menyambungkan serializer wire ABI Phase 232 ke kontrak host FFI dengan buffer biner dan handle surface, bukan objek perintah TypeScript.

## Implementasi

- `BindingWireNativeARM64` menetapkan metode `executeWire(handle, bytes, count)`.
- Transport membuat snapshot privat `Uint8Array` untuk mencegah perubahan buffer dari pemanggil.
- Validasi versi ABI, handle, lease framebuffer, jumlah perintah, status native, dan jumlah perintah yang benar-benar selesai.
- Batch dieksekusi berurutan; `tutup()` menolak batch baru dan menunggu batch yang telah diterima.
- Pemilik mapping tetap bertanggung jawab mempertahankan lease sampai transport ditutup.

## Kontrak host FFI

Host harus mengimplementasikan `executeWire` terhadap fungsi C `nusantara_arm64_desktop_compositor_execute_wire_v1`, meneruskan byte buffer dan panjang tepat `count * 24`, lalu menerjemahkan result C menjadi `HasilBridgeNativeARM64`. Host wajib menjamin buffer dapat dibaca selama pemanggilan native dan surface handle valid. Jangan menyimpan pointer buffer setelah fungsi kembali.

## Batas validasi

Pengujian memakai binding tiruan untuk menguji kontrak, antrean, status, dan lease. Ini belum menyediakan Node-API/JNI/FFI konkret, belum menghubungkan kompositor TypeScript ke fungsi C pada runtime, dan bukan bukti QEMU atau perangkat keras.
