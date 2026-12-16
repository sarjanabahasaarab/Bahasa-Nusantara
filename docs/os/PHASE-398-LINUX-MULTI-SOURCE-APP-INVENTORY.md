# Fase 398 — Inventaris aplikasi Linux multi-sumber

## Sumber yang diperiksa
- **dpkg**: hanya paket dengan status `installed`.
- **Flatpak**: hanya aplikasi Flatpak, tidak memasukkan runtime.
- **Snap**: daftar paket aktif dari `snap list`.
- **AppImage**: berkas executable dengan ekstensi `.AppImage` pada direktori standar `~/Applications`, `/opt/appimages`, dan `/usr/local/share/appimages`.

## Kontrak dan pembatasan
- Semua sumber digabung dalam satu inventaris dan menggunakan namespace ID terpisah (`linux.dpkg.*`, `linux.flatpak.*`, `linux.snap.*`, `linux.appimage.*`).
- Maksimal 2.000 aplikasi untuk seluruh sumber.
- Ukuran AppImage dibaca dari metadata berkas; ukuran paket dpkg, Flatpak, dan Snap belum tersedia dan bernilai `null`.
- Status kesehatan dan izin tetap `tidak-diketahui` / kosong. Keberadaan paket bukan bukti aplikasi aman atau sehat.
- Perintah yang dijalankan tetap tetap dan memakai argv tanpa shell. Renderer tidak dapat memilih executable atau argumen.
- Kegagalan satu pengelola paket tidak menggagalkan sumber lain.
- Inventaris bersifat baca-saja; belum ada instalasi, pembaruan, atau penghapusan.

## Batasan AppImage
AppImage tidak memiliki katalog sistem universal. Fase ini hanya menemukan berkas executable pada tiga direktori standar, bukan memindai seluruh disk. AppImage yang disimpan di lokasi lain belum terdeteksi.

## Validasi
Workflow Linux WebKitGTK menjalankan pemeriksaan statis Fase 396 dan Fase 398, mengompilasi host C, dan menjalankan smoke test pada Xvfb.
