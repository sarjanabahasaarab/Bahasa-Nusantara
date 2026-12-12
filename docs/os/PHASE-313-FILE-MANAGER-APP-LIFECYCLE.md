# Fase 313 — Siklus Hidup Aplikasi Berkas

## Tujuan
Mengikat peluncuran aplikasi Berkas pada menu Mulai dengan mount gate dan renderer desktop.

## Implementasi
- Meluncurkan atau memfokuskan jendela aplikasi Berkas.
- Memeriksa identitas aplikasi pada window manager sebelum mengikat renderer.
- Membuka binding renderer hanya setelah mount gate menerima volume yang sudah dipulihkan.
- Mencegah binding ganda ketika pemanggilan open berulang.
- Jika mount gagal pada jendela yang baru dibuat, jendela dibatalkan.
- Saat tutup, renderer dilepas lebih dahulu; jendela ditutup setelah pelepasan berhasil.
- Jika penutupan jendela gagal setelah detach, binding dipulihkan sebagai rollback.

## Batasan
- Modul ini merupakan adaptor lifecycle; belum mengubah event loop global atau driver mouse/touch fisik.
- Model penyimpanan masih bergantung pada objek runtime yang disediakan pemanggil.
- Tidak mengklaim driver NVMe/eMMC/SD atau persistensi perangkat keras telah selesai.

## Pengujian
Workflow mengompilasi C11 ketat dengan peringatan sebagai galat dan AddressSanitizer/UndefinedBehaviorSanitizer.
