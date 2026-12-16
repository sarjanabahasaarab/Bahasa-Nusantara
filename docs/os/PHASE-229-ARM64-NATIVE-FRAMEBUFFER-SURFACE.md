# Fase 229 — ARM64 Native Framebuffer Surface

## Hasil
- Menambahkan surface C native yang hanya dapat diikat ke mapping framebuffer ARM64 yang aktif, lengkap, dan tidak membutuhkan page-table rebuild.
- Memvalidasi kecocokan physical base, byte length, mapped length, stride, dimensi, serta format pixel FDT.
- Menyediakan operasi pixel, fill rectangle dengan clipping, dan blit RGBA berdasarkan damage rectangles.
- Mendukung empat format FDT: A8R8G8B8, X8R8G8B8, A8B8G8R8, X8B8G8R8.
- Tidak mengambil alih atau melepas lease mapping; pemilik mapping tetap bertanggung jawab atas lifetime dan unmap.

## Batasan
Fase ini menambahkan primitive render native di atas mapping yang sudah aktif. Belum ada pemanggilan dari `boot-main.c`, belum ada compositor native C, dan belum ada aktivasi MMU atau klaim tampilan desktop saat boot. Pemanggil wajib memastikan pointer virtual mapping benar-benar dapat diakses pada EL1 dan tidak melakukan unmap selama surface dipakai.

## Pengujian
Workflow khusus mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan menjalankan tes buffer software sintetis. Tes ini bukan pengganti pengujian QEMU atau perangkat fisik.
