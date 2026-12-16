# Phase 266 — Penyerahan Permintaan Gambar Ulang ke Renderer

## Tujuan
Memastikan permintaan gambar ulang dari runtime desktop dapat dikirim ke callback renderer dan tidak hilang ketika renderer gagal.

## Perubahan
- Menambahkan callback `nusantara_arm64_desktop_runtime_redraw_fn_v1`.
- Menambahkan API `nusantara_arm64_desktop_runtime_render_pending_v1`.
- Jika tidak ada permintaan gambar ulang, callback tidak dipanggil.
- Jika callback berhasil, permintaan ditandai selesai.
- Jika callback gagal, `redraw_pending` tetap aktif agar loop desktop dapat mencoba kembali.
- Menambahkan status `NUSANTARA_ARM64_DESKTOP_RUNTIME_RENDER_ERROR`.

## Pengujian
Workflow C11 dengan `-Wall -Wextra -Werror -pedantic` memeriksa callback kosong, kegagalan renderer, retry berhasil, dan tidak adanya pemanggilan berulang saat tidak ada permintaan.

## Batasan
Callback menjadi penghubung ke renderer/session compositor yang dipilih oleh pemilik runtime. Fase ini tidak mengasumsikan hardware framebuffer tersedia dan tidak mengklaim validasi perangkat ARM64 fisik.
