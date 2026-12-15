# Phase 218 — Renderer splash framebuffer NUSANTARA OS

## Tujuan

Menyediakan renderer awal untuk menggambar identitas visual NUSANTARA OS pada
linear framebuffer yang **sudah dipetakan dan diserahkan oleh HAL**. Renderer
menggunakan permukaan terbatas yang sudah ada, mendukung RGB/BGR 24/32-bit,
pitch dengan padding, dan clipping pada batas layar.

## Implementasi

- Latar navy bergradasi.
- Lambang prosedural bergaya gerbang Nusantara dengan aksen emas.
- Pita merah-putih di bawah lambang.
- Dua garis indikator pemuatan merah-putih di area bawah layar; frame dapat digambar ulang secara deterministik dengan penghitung frame, bergerak berlawanan arah dan membungkus tanpa timer internal.
- Geometri diskalakan berdasarkan resolusi dan seluruh penulisan melewati
  `LinearFramebufferSurface`.
- Resolusi di bawah 64×48 ditolak tanpa menulis ke buffer.

## Batas integrasi yang disengaja

Phase ini **belum mengaktifkan tampilan splash di jalur boot kernel**. Renderer
tidak mencari atau memetakan alamat fisik, tidak mengubah page table, dan tidak
menganggap descriptor framebuffer yang sekadar tervalidasi sebagai framebuffer
yang siap ditulis. Pemanggil native hanya boleh mengadaptasikan permukaan ini
setelah pemetaan framebuffer berhasil dan rentang memori dinyatakan aman.

`drawNusantaraBootSplashFrame(surface, frame)` menyediakan frame animasi yang dapat dipanggil oleh loop boot; `MappedFramebuffer.tampilkanSplashNusantara(frame)` hanya menerima frame setelah mapping aktif. Fungsi ini tidak membuat timer atau loop sendiri, dan belum dipanggil dari entry boot kernel.

Renderer juga belum memuat SVG/JPEG atau menggambar teks/font. Lambang yang
digambar adalah bentuk prosedural ringkas, bukan rasterisasi persis dari SVG
branding. Tahap berikutnya perlu menghubungkan adapter native setelah kontrak
pemetaan x86_64/ARM64 benar-benar menyediakan buffer yang dapat ditulis, lalu
memvalidasi tampilan melalui QEMU dan perangkat nyata.

## Pengujian

Workflow Phase 218 menjalankan tes RGB 32-bit, BGR 24-bit, gerak indikator antar-frame, validasi nomor frame, pitch padding,
resolusi minimum, clipping, serta validasi argumen. Pemeriksaan ini membuktikan
kontrak buffer host-side, bukan bukti boot visual pada perangkat keras.
