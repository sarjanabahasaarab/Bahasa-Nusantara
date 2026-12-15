# Phase 267 — Jembatan Runtime Desktop ke Renderer Native

## Tujuan

Menghubungkan antrean redraw dari koordinator desktop (Phase 266) ke renderer jendela native ARM64 (Phase 244), lalu meneruskan perintah gambar melalui sesi desktop dan compositor framebuffer.

## Implementasi

- `desktop-runtime-renderer-v1` menyediakan konteks berisi sesi desktop, deskriptor framebuffer, dan lease pemetaan framebuffer yang dipinjam dari pemilik boot.
- Callback kompatibel langsung dengan `nusantara_arm64_desktop_runtime_render_pending_v1`.
- Callback menjalankan `nusantara_arm64_desktop_window_renderer_render_v1` dengan window manager dan workspace aktif dari runtime.
- Status sesi dan penghitung hasil render disimpan untuk diagnostik.
- Jika konteks/lease tidak tersedia atau render gagal, callback melaporkan kegagalan sehingga runtime mempertahankan permintaan redraw untuk dicoba kembali.
- Objek framebuffer, mapping, dan session tidak dimiliki adapter; pemilik boot wajib menjaga masa hidup lease dan menserialisasi akses serta teardown.

## Validasi

Workflow Phase 267 mengompilasi modul runtime, renderer, session, compositor, dan pengujian dengan C11 serta `-Wall -Wextra -Werror -pedantic`.

Pengujian memastikan dispatch mencapai adapter, kondisi boot yang belum menyediakan session/framebuffer ditolak dengan aman, redraw tidak dihapus pada kegagalan, dan permintaan yang sudah dikonsumsi tidak dikirim ulang.

## Batasan

Pengujian CI ini tidak membuktikan tampilan pada perangkat ARM64 fisik. Aktivasi otomatis pada jalur boot/compositor dan uji framebuffer perangkat nyata tetap menjadi pekerjaan integrasi lanjutan.
