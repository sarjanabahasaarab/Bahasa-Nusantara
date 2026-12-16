# Phase 279 — Interaksi Pengelola Berkas

## Perubahan
- Pemilihan satu atau banyak item, maksimum 128 item.
- Menu konteks menyediakan salin/pindah/ganti nama untuk satu item; hapus tersedia untuk pilihan banyak item.
- Alur konfirmasi penghapusan: minta konfirmasi, batal, atau setujui.
- Setelah berhasil, daftar dimuat ulang dan pilihan dibersihkan.
- Pengujian C11 dengan peringatan ketat dan AddressSanitizer/UndefinedBehaviorSanitizer.

## Kontrak renderer
Renderer/event dispatcher dapat membaca selected[], selection_count, context_menu_open, context_menu_flags, dan delete_confirmation_open untuk menggambar sorotan, menu konteks, dan dialog. Input harus memanggil API interaksi terkait.

## Batasan
- Ini model status/API, belum menggambar menu/dialog atau mendaftarkan event mouse/keyboard pada renderer ARM64.
- Penghapusan masih mengubah metadata RAM, bukan byte berkas di media penyimpanan.
- Multi-hapus berjalan berurutan; bila operasi gagal di tengah, hasil sebelumnya tidak otomatis dibatalkan.
- Belum ada hapus direktori, undo, tempat sampah, izin akses, atau penyimpanan persisten.

## Validasi
Workflow ARM64 File Manager Interaction Phase 279 mengompilasi C11 dengan -Wall -Wextra -Werror -pedantic dan sanitizer. Status lulus harus dilihat dari GitHub Actions.
