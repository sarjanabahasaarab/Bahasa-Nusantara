# Phase 240 — Penghubung Framebuffer Kernel ke Renderer Desktop

## Tujuan

Menyediakan jalur integrasi terkontrol dari renderer software desktop NUSANTARA
ke view memori yang telah dipetakan oleh objek `MappedFramebuffer`.

## Implementasi

- `src/gui/render/kernel-mapped-framebuffer-backend.ts` mengadaptasi
  `MappedFramebuffer.surface.getMemoryView()` ke backend RGBA/BGRA desktop.
- Hanya mode framebuffer 32-bit RGB/BGR yang diterima.
- Adapter menolak pembuatan backend jika framebuffer belum aktif.
- Setelah `MappedFramebuffer.tutup()`, backend berstatus
  `tidak_tersedia` dan tidak lagi menulis melalui view lama.
- Renderer tetap menggunakan jalur damage rectangle; penyalinan piksel
  dibatasi ke area yang diminta.
- Ekspor publik tersedia melalui `src/gui/index.ts`.

## Batasan yang wajib dipahami

Phase ini adalah penghubung perangkat lunak antara dua kontrak TypeScript.
Phase ini **tidak** melakukan pemetaan alamat fisik, mengaktifkan mode video,
menangani cache CPU, menginisialisasi GPU, atau memanggil renderer dari entry
kernel native. Semua hal tersebut tetap menjadi tanggung jawab native HAL dan
jalur boot kernel. Karena itu, implementasi ini belum membuktikan bahwa desktop
grafis sudah tampil saat boot pada PC fisik atau QEMU.

Desktop React pada `src/desktop/NusantaraDesktop.tsx` juga tetap merupakan
pratinjau UI host/browser, bukan desktop native kernel.

## Pengujian

- `pengujian/gui/uji_kernel_mapped_framebuffer_desktop_fase240.ts`
  memeriksa penulisan piksel RGBA ke view hasil mapping, status adapter,
  penolakan penulisan setelah unmap, dan penolakan mode 24-bit.
- Suite Phase 218 dan 219 kini dimasukkan ke rantai `npm test`.
- Suite desktop Phase 224, 225, 228, dan 240 juga dimasukkan ke rantai
  `npm test` agar regresi UI, window manager, backend, dan adapter
  framebuffer terdeteksi bersama.

## Status

Implementasi dan test contract telah ditambahkan ke branch `main`.
Status runtime native tetap **BELUM DIVERIFIKASI** sampai native HAL
menghubungkan pemetaan framebuffer dan loop render desktop ke kernel entry,
kemudian lulus CI/QEMU serta pengujian perangkat.
