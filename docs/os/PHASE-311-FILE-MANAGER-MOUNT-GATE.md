# Fase 311 — Gerbang Pembukaan File Manager

Fase ini menambahkan pengaman antara proses mount Fase 310 dan binding UI File Manager.

## Perilaku
- UI tidak dapat diikat sebelum volume berstatus mounted.
- Controller wajib menunjuk store metadata yang sama dengan store yang telah diverifikasi saat mount.
- Interaction wajib menunjuk controller yang sama.
- Binding dilakukan melalui callback agar adapter UI/runtime dapat dipasang tanpa mengikat modul inti ke compositor.
- Kegagalan callback tidak mengaktifkan gate.
- Gate hanya dapat dibuka sekali dan dapat ditutup untuk melepas binding UI.

## Integrasi runtime
Pemanggil runtime memberikan callback yang meneruskan binding ke `nusantara_arm64_desktop_window_renderer_bind_file_manager_v1`. Saat gate tertutup, pemanggil harus menahan pembukaan jendela Berkas.

## Batasan
Ini menyediakan gerbang lifecycle dan kontrak integrasi; belum mengubah event loop desktop atau proses peluncuran aplikasi secara otomatis. Driver disk dan validasi mount fisik tetap belum tersedia.
