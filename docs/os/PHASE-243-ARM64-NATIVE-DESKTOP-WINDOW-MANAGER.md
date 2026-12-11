# Phase 243 — Pengelola Jendela Desktop Native ARM64

Status: implementasi awal dan kontrak C11; integrasi input fisik dan compositor boot masih tahap berikutnya.

## Ruang lingkup

Modul `desktop-window-manager-v1` menyediakan pengelolaan keadaan jendela freestanding tanpa allocator:

- Kapasitas tetap 16 jendela dan ID nonnol.
- Posisi dibatasi agar bilah judul tetap dapat dijangkau.
- Fokus dan urutan-z.
- Lapisan `always-on-top` untuk hit-test.
- Pemindahan, pengubahan ukuran, minimalkan, maksimalkan, pulihkan, dan tutup.
- Penanda workspace pada setiap jendela dan penyaringan hit-test berdasarkan workspace.
- Hit-test koordinat untuk memilih jendela paling atas.
- Pemeriksaan batas layar, ukuran, status, dan kapasitas.

## Batas integrasi

Modul ini adalah mesin keadaan jendela native, bukan driver keyboard/mouse dan belum menjadi event loop desktop. Ia belum mengirim perintah gambar ke compositor atau membuat aplikasi pengguna tampil sebagai jendela. Integrasi berikutnya perlu menghubungkan snapshot/geometri jendela dengan compositor ARM64, lalu mengirim event pointer dan keyboard dari driver input.

## Validasi

Workflow `ARM64 Native Desktop Window Manager — Phase 243` mengompilasi modul dan pengujian menggunakan C11 ketat (`-Wall -Wextra -Werror -pedantic`). Pengujian mencakup geometri, batas layar, fokus, urutan-z, hit-test, resize dengan batas min/max, status jendela, penanda workspace, penutupan, dan kapasitas. Status lulus hanya boleh dicatat setelah GitHub Actions selesai dengan sukses.

## Kontrak kepemilikan dan konkurensi

Struktur manager memiliki penyimpanan statis di dalam objek yang diberikan pemanggil. Tidak ada alokasi dinamis, syscall, mutex, atau kepemilikan framebuffer. Pemanggil kernel wajib menserialisasi seluruh operasi dan menghubungkan jendela dengan permukaan compositor yang valid.
