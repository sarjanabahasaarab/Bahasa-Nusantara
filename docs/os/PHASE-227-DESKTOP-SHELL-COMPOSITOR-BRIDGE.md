# Fase 227 — Penghubung Desktop Shell dan Compositor

Adapter menyinkronkan snapshot PengelolaDesktop ke KompositorDesktop: pendaftaran dan penghapusan permukaan, posisi/ukuran, status minimalkan, always-on-top, fokus, serta callback renderer dan input.

**Batasan:** ini integrasi framework TypeScript. Belum menghubungkan renderer ke framebuffer fisik/kernel atau driver HID/USB/PS/2. Belum membuktikan desktop native berjalan saat boot.

Validasi: `npx tsx pengujian/gui/uji_penghubung_kompositor_fase227.ts`, `npm run lint`, dan `npm run build`.