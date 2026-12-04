# Phase 219 — Gerbang aktivasi splash framebuffer yang aman

## Perubahan

Phase ini menghubungkan renderer Phase 218 ke objek `MappedFramebuffer`
melalui metode `tampilkanSplashNusantara()`. Metode hanya meneruskan gambar
ke surface ketika objek masih aktif, yaitu setelah `MappedFramebuffer.buka()`
berhasil menyelesaikan validasi rentang, pemetaan HAL, pemeriksaan ukuran view,
dan pembuatan surface.

Setelah `tutup()` berhasil melepas pemetaan, metode menolak menggambar.
Descriptor boot yang hanya tervalidasi tidak memiliki API untuk mengaktifkan
splash; ia harus melewati adapter pemetaan terlebih dahulu.

## Pengujian

- Pemetaan berhasil lalu lambang benar-benar ditulis ke view framebuffer.
- Descriptor tervalidasi saja tidak memiliki metode aktivasi.
- Setelah unmap, splash mengembalikan `false` dan tidak mengubah buffer.
- Penutupan berulang tetap idempoten.
- Renderer Phase 218 dan pemeriksaan tipe TypeScript dijalankan kembali.

## Batas klaim

Ini adalah integrasi pada kontrak HAL TypeScript, bukan bukti bahwa jalur boot
kernel native x86_64 atau ARM64 telah memanggil metode tersebut. Implementasi
mapper native dan pemanggilan dari urutan boot kernel tetap harus diselesaikan
dan diuji melalui build kernel, QEMU, lalu perangkat fisik. Jangan menulis ke
framebuffer hanya karena tag Multiboot2/FDT berhasil diparse.
