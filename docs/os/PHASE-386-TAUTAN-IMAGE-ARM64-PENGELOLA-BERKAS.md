# Fase 386 — Perbaikan tautan image ARM64 untuk Pengelola Berkas

## Temuan
Build image ARM64 gagal pada tahap linker karena `desktop-window-renderer-v1.c` memanggil dua simbol yang belum masuk ke daftar sumber image:
- `nusantara_arm64_file_manager_scene_build_v1`
- `nusantara_arm64_file_manager_compositor_append_v1`

Implementasi dan header kedua fungsi sudah ada di pohon sumber; masalahnya berada pada manifest `scripts/build-arm64-image.mjs`.

## Perubahan
Menambahkan scene desktop dan rangkaian modul Pengelola Berkas ke daftar sumber image:
- scene shell desktop;
- model grid dan renderer grid;
- model scroll dan renderer scrollbar;
- compositor Pengelola Berkas.

Build script juga memeriksa kedua simbol Pengelola Berkas sebagai simbol wajib agar regresi manifest terdeteksi lebih awal.

## Verifikasi
Workflow ARM64 image/QEMU harus membuktikan kompilasi, tautan ELF, pembentukan image, dan boot serial. Penambahan sumber saja tidak dianggap sebagai bukti boot berhasil.
