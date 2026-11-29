# Phase 146 — ARM64 Boot Memory Reservations

## Tujuan
Menyediakan tahap bootstrap yang aman untuk membangun PMM dari rentang RAM yang telah ditemukan platform, lalu mencadangkan seluruh rentang yang masih dimiliki proses boot sebelum allocator digunakan subsistem kernel.

## Implementasi
- `boot-memory.c/.h` menerima daftar extent RAM yang telah divalidasi oleh lapisan platform.
- Semua reservation diperiksa alignment 4 KiB, overflow, dan keanggotaan penuh dalam satu extent RAM sebelum PMM diinisialisasi.
- Reservation diterapkan sebelum PMM dikembalikan kepada pemanggil; bitmap dan seluruh penyimpanan tetap caller-owned.
- Kegagalan reservation tidak menerbitkan allocator dalam keadaan initialized.
- Cocok untuk rentang image kernel, stack boot, DTB/boot handoff, dan workspace awal setelah alamat serta ukurannya diketahui.

## Validasi
Tes strict C11 memverifikasi reservation image/stack/workspace, alokasi pertama melewati frame yang dicadangkan, penolakan rentang di luar RAM, dan penolakan alignment yang salah.

## Batasan
Phase ini belum membaca Device Tree Blob (DTB), belum menemukan RAM dari firmware/QEMU, belum menentukan ukuran DTB atau batas image secara otomatis, dan belum dipanggil oleh `image.S`. Pemanggil tetap wajib memberikan RAM extent yang sah serta reservation yang lengkap. Belum ada aktivasi MMU atau sertifikasi perangkat fisik.
