# Fase 228 — Backend Framebuffer Desktop

## Tujuan
Menambahkan jalur presentasi software dari raster widget GUI menuju buffer framebuffer linear yang disediakan oleh host/platform.

## Komponen
- `BackendFramebufferLinearDesktop`: memvalidasi dimensi, stride, kapasitas buffer, dan format RGBA/BGRA/RGBX/BGRX 32-bit.
- Penyalinan hanya dilakukan pada area damage yang beririsan dengan permukaan dan layar.
- Callback `flush` menerima area yang benar-benar diperbarui.
- `BackendFramebufferTidakTersedia`: backend fail-closed untuk lingkungan yang belum menyediakan framebuffer.
- `RendererKompositorFramebufferDesktop`: menghubungkan `PerenderDesktop` dengan backend presentasi dan dapat dipakai sebagai callback `gambarJendela` pada `PenghubungDesktopKompositor`.

## Batasan penting
Buffer adalah `Uint8Array` yang diberikan host. Fase ini tidak memetakan alamat fisik, tidak mengatur page table/MMU, tidak mengaktifkan driver GPU/display, dan belum menghubungkan backend ke jalur boot kernel. Backend linear ini adalah kontrak framework/software; keberhasilan pengujian bukan bukti layar desktop native telah tampil pada perangkat.

## Pengujian
Jalankan:

```sh
npx tsx pengujian/gui/uji_backend_framebuffer_desktop_fase228.ts
npm run lint
npm run build
```
