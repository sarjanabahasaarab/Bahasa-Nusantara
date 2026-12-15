# Phase 268 — Integrasi Renderer pada Boot Desktop ARM64

## Perubahan

- Jalur build kernel kini menautkan text renderer, window renderer, dan adapter runtime-renderer ke image ARM64.
- Setelah framebuffer dan sesi desktop aktif, boot menginisialisasi desktop runtime dan membuat jendela awal **BERKAS** pada framebuffer yang cukup besar.
- Permintaan redraw awal dikirim melalui `nusantara_arm64_desktop_runtime_render_pending_v1` ke adapter Phase 267, lalu ke window renderer dan compositor native.
- Framebuffer kecil tetap menampilkan shell awal yang telah divalidasi; jendela awal dilewati agar tidak membuat geometri yang terpotong.
- Scratch buffer window renderer dipindahkan dari stack ke BSS statis. Kernel saat ini memiliki stack aktif 16 KiB, sedangkan buffer perender melebihi kapasitas tersebut. Pemanggilan renderer harus diserialisasi karena buffer digunakan bersama.

## Validasi

Workflow Phase 268 membangun image ARM64 freestanding memakai Clang/LLD/LLVM, memeriksa simbol wajib termasuk callback runtime-renderer dan window renderer, lalu memastikan image hasil build tidak kosong.

## Batasan

Keberhasilan build/link bukan bukti tampilan visual pada perangkat ARM64 fisik. Boot QEMU dengan framebuffer dan pemeriksaan UART tetap harus lulus untuk mengonfirmasi jalur runtime; perangkat fisik masih memerlukan pengujian terpisah.
