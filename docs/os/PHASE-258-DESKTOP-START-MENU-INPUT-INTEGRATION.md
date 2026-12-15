# Phase 258 — Integrasi Start Menu, Taskbar, dan Input Desktop

## Tujuan
Menyatukan Start Menu native, Taskbar, input pointer, dan Window Manager melalui satu pengendali shell desktop ARM64.

## Implementasi
- Klik area launcher kiri bawah (48 piksel) membuka Start Menu.
- Klik tile saat menu terbuka meluncurkan aplikasi melalui Window Manager dan menutup menu.
- Klik di luar menu menutup menu lalu meneruskan interaksi ke kontrol desktop di bawahnya.
- Klik item Taskbar memfokuskan jendela atau memulihkan jendela yang diminimalkan.
- Event pointer lain diteruskan melalui antrean input router dan pointer controller yang sudah ada.
- Pembuatan frame menggabungkan perintah gambar Taskbar dan Start Menu dalam satu buffer terbatas.
- Kapasitas gabungan dibatasi berdasarkan kapasitas jendela dan perintah menu; tidak ada alokasi dinamis.

## Pengujian
Workflow Phase 258 mengompilasi modul Window Manager, pointer/keyboard controller, input router, Taskbar, Start Menu, dan shell controller sebagai satu program C11 dengan peringatan ketat. Pengujian memeriksa toggle menu, peluncuran aplikasi, penutupan menu melalui klik luar, aktivasi Taskbar, pemulihan jendela, dan batas kapasitas frame.

## Batasan
- Area launcher kiri bawah menggunakan zona klik 48 piksel; visual ikon launcher masih perlu disediakan oleh shell renderer.
- Renderer teks/ikon belum tersedia pada kontrak compositor yang ada.
- Belum tersambung ke perangkat pointer/framebuffer fisik dan belum disertifikasi pada perangkat ARM64.
- Shell controller merupakan lapisan integrasi API; pengaktifan loop frame pada image OS tetap memerlukan pemanggil runtime desktop.
