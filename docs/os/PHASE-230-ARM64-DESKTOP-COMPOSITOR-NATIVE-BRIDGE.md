# Phase 230 — ARM64 Desktop Compositor Native Bridge

## Tujuan

Menyediakan kontrak perintah gambar yang terbatas dan dapat diuji antara kompositor desktop dan permukaan framebuffer native ARM64 yang diperkenalkan pada Phase 229.

## Implementasi

- ABI C menerima daftar perintah gambar dengan jenis `PIXEL` dan `FILL_RECT`.
- Jumlah perintah dibatasi hingga 4096 per pemanggilan.
- Eksekusi berurutan dan melaporkan jumlah perintah serta piksel yang telah selesai.
- Perintah yang tidak dikenal, argumen tidak sah, ukuran berlebih, dan kegagalan permukaan ditolak.
- Kontrak tidak mengalokasikan memori dan tidak mengambil alih kepemilikan mapping framebuffer.

## Batas integrasi

Ini adalah sisi native dari kontrak adapter. Runtime TypeScript belum memanggil fungsi C ini secara langsung. Platform harus menyediakan binding FFI yang eksplisit, memvalidasi ABI, menjaga mapping tetap hidup, dan menyerialisasi akses framebuffer sebelum kompositor dapat menggunakannya.

Modul ini tidak mengaktifkan MMU, tidak mengubah page table, tidak memetakan alamat fisik, tidak menghubungkan input HID, dan tidak dipanggil dari jalur boot. Pengujian memakai buffer software sintetis; hasilnya bukan bukti boot QEMU atau perangkat ARM64 fisik.

## Pengujian

Workflow khusus mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` lalu menjalankan pengujian buffer sintetis untuk gambar piksel, persegi, validasi argumen, batas perintah, dan pelaporan prefix saat gagal.
