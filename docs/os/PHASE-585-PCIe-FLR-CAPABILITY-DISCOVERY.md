# Phase 585 — Penemuan kapabilitas PCIe FLR

## Tujuan
Mendeteksi apakah sebuah fungsi PCI memiliki kapabilitas PCI Express dan mengiklankan dukungan Function Level Reset (FLR).

## Implementasi
- Memeriksa bit Status.Capabilities List pada konfigurasi PCI.
- Menelusuri daftar kapabilitas konvensional dengan batas iterasi.
- Memvalidasi rentang dan alignment pointer serta mendeteksi siklus.
- Mengenali PCI Express Capability ID 0x10.
- Membaca Device Capabilities dan bit FLR Capable (bit 28).
- Menahan akses konfigurasi di dalam transport lock.

## Batas keselamatan
Fase ini hanya membaca konfigurasi. Tidak ada penulisan Device Control, tidak ada pemicu FLR, dan tidak ada klaim perangkat telah reset atau DMA telah quiescent. Dukungan FLR yang terdeteksi bukan izin otomatis untuk mereset perangkat. Sebelum implementasi pemicu FLR, alur harus memastikan Bus Master dinonaktifkan, permintaan DMA tertangani, fungsi perangkat berada dalam kondisi aman, serta sinkronisasi interrupt dan batas waktu reset didefinisikan.

## Pengujian
Workflow mengompilasi strict C11 dengan `-Wall -Wextra -Werror -pedantic` dan menjalankan mock config-space untuk kasus FLR didukung/tidak didukung, daftar kosong, pointer rusak, siklus, BDF tidak valid, dan argumen null. Tidak menjalankan port I/O nyata, QEMU, atau perangkat fisik.
