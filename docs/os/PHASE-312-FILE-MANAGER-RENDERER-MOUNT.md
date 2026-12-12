# Fase 312 — Integrasi Gerbang Mount ke Renderer Desktop

Fase ini menyediakan adapter konkret dari mount gate Fase 311 ke API binding File Manager pada desktop window renderer.

## Perilaku
- Membuka binding renderer hanya setelah boot recovery menandai volume mounted.
- Meneruskan controller, interaction, dan scroll state ke `nusantara_arm64_desktop_window_renderer_bind_file_manager_v1`.
- Menolak pembukaan ganda.
- Menutup integrasi dengan mengirim tiga pointer NULL agar renderer melepas model.
- Menyimpan referensi lifecycle dan mengosongkannya setelah detach sukses.

## Berkas
- `file-manager-renderer-mount-v1.h/.c`
- `pengujian/os/uji_arm64_file_manager_renderer_mount_fase312.c`
- workflow khusus dan dokumen fase.

## Batasan
Adapter ini menghubungkan mount gate ke renderer, tetapi belum mengubah launcher atau event loop global untuk memanggil open/close secara otomatis. Runtime pemanggil tetap harus menjalankan open setelah mount sukses dan close sebelum membebaskan model. Pengujian memakai stub renderer; bukan boot perangkat fisik.
