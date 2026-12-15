# Phase 255 — Kontrol Jendela Desktop ARM64

## Tujuan
Menyediakan tombol kontrol jendela yang terlihat dan dapat digunakan dengan penunjuk: perkecil, maksimalkan/pulihkan, dan tutup.

## Implementasi
- Renderer menggambar tiga kontrol pada sisi kanan bilah judul untuk jendela dengan lebar minimal 64 piksel.
- Pengendali penunjuk mengenali area tombol dan meneruskan aksi ke window manager.
- Tombol maksimalkan bersifat toggle: maksimalkan saat normal, pulihkan saat sudah maksimal.
- Kapasitas perintah renderer dinaikkan menjadi tujuh per jendela dan pemeriksaan kapasitas mengikuti batas tersebut.

## Validasi otomatis
Workflow `.github/workflows/arm64-desktop-window-chrome-phase255.yml` mengompilasi komponen C11 dengan peringatan ketat dan menjalankan uji:
- jumlah dan posisi perintah gambar tombol;
- maksimalkan dan pulihkan melalui klik;
- perkecil dan tutup melalui klik;
- jendela sempit tidak menggambar kontrol yang saling bertumpuk.

## Batasan
Ini menguji logika renderer dan hit-testing di host CI. Belum membuktikan tampilan fisik pada framebuffer perangkat ARM64, dukungan mouse/touch fisik, atau integrasi taskbar untuk memulihkan jendela yang diperkecil.
