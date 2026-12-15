# Phase 246 — Pengendali Keyboard Desktop Native ARM64

Status: pengendali shortcut keyboard generik untuk pengelola jendela. Belum terhubung ke driver keyboard fisik atau event loop boot.

## Shortcut yang tersedia

- Alt+Tab: berpindah fokus ke jendela berikutnya pada workspace pengendali.
- Alt+F4: menutup jendela aktif pada workspace tersebut.
- Super+Panah Atas: memaksimalkan jendela aktif.
- Super+Panah Bawah: mengembalikan jendela maksimal ke ukuran sebelumnya; jika tidak maksimal, meminimalkannya.
- Event key-up diabaikan untuk mencegah shortcut dijalankan dua kali.

Kode tombol memakai USB HID usage ID. Adapter perangkat harus menerjemahkan laporan keyboard menjadi key event dan modifier yang sesuai.

## Batasan

Belum ada driver USB HID, Bluetooth, PS/2, repeat policy, teks/IME, maupun pengiriman karakter ke aplikasi. Modul ini hanya menjalankan shortcut pengelolaan jendela; belum tersambung ke event loop desktop.

## Validasi

Workflow Phase 246 mengompilasi pengelola jendela dan pengendali keyboard dengan C11 ketat. Tes mencakup Alt+Tab, Alt+F4, maximize, restore, minimize, key-up, dan tipe event tidak dikenal.
