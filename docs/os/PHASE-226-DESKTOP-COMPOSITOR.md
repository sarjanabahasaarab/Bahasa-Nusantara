# Fase 226 — Desktop Compositor dan Sistem Input

Fase ini menambahkan orkestrasi permukaan desktop: urutan z, lapisan selalu-di-atas, damage region yang dipotong ke layar dan digabung, gambar ulang selektif, hit-test dari atas, fokus saat pointer ditekan, pointer capture sampai dilepas, koordinat lokal, serta routing keyboard ke permukaan fokus.

**Batas implementasi:** ini compositor tingkat framework TypeScript. Callback gambar diserahkan ke backend platform. Ini belum menjadi compositor kernel/native, belum mengakses framebuffer fisik, belum membaca perangkat PS/2/USB/HID, dan belum membuktikan tampilan saat boot ISO atau perangkat fisik.

Pengujian: `npx tsx pengujian/gui/uji_desktop_compositor_fase226.ts`, `npm run lint`, dan `npm run build`.