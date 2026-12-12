# Phase 254 — Ubah Ukuran Jendela dengan Pointer

## Tujuan
Menyediakan interaksi ubah ukuran jendela desktop ARM64 melalui area pegangan di sudut kanan bawah, tanpa mengganggu perilaku seret bilah judul yang sudah ada.

## Implementasi
- Menambahkan status tangkapan resize dan geometri awal ke pointer controller.
- Klik kiri pada pegangan 12×12 piksel di sudut kanan bawah jendela normal yang memiliki flag RESIZABLE akan memulai resize.
- Gerakan pointer menghitung ukuran dari geometri awal (bukan delta kumulatif), lalu menerapkan batas minimum dan maksimum window manager.
- Tombol dilepas untuk mengakhiri tangkapan.
- Jendela tanpa flag RESIZABLE tidak memasuki mode resize.
- Perilaku drag titlebar yang lama tetap dipertahankan.

## Pengujian
Workflow Phase 254 mengompilasi dengan C11 ketat dan menguji pembesaran, pengecilan hingga batas minimum, pelepasan tangkapan, serta jendela non-resizable.

## Batasan
Uji ini memverifikasi logika controller pada host CI. Driver mouse/touch fisik dan jalur input perangkat ARM64 tetap memerlukan validasi terpisah.
