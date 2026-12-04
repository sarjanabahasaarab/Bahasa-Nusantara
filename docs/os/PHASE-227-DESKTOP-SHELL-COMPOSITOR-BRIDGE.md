# Fase 227 — Penghubung Desktop Shell dan Compositor

Fase ini menambahkan adapter yang menyinkronkan snapshot `PengelolaDesktop` ke `KompositorDesktop`: pendaftaran permukaan, geometri, status minimalkan/tampilkan, always-on-top, fokus, dan penghapusan jendela yang sudah ditutup. Callback renderer dan input disediakan oleh backend aplikasi.

Batasan: adapter berjalan di framework TypeScript. Ia belum mengikat renderer ke framebuffer fisik/kernel, belum menerjemahkan protokol input HID/USB/PS/2, dan belum membuktikan desktop native tampil saat boot.

Validasi: `npx tsx pengujian/gui/uji_penghubung_kompositor_fase227.ts`, `npm run lint`, `npm run build`.