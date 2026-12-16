# Phase 247 — Router Event Input Desktop ARM64

Status: antrean event dan dispatcher yang menghubungkan event ternormalisasi ke controller pointer Phase 245 dan keyboard Phase 246. Belum menjadi driver perangkat.

## Kemampuan
- Antrean FIFO tetap 64 event tanpa alokasi dinamis.
- Event pointer gerak/tombol dan keyboard tekan/lepas.
- Pemrosesan satu event atau batch terbatas.
- Saat penuh, event terbaru ditolak dan penghitung dropped bertambah.
- Statistik event berhasil dan gagal.
- Validasi tipe event sebelum masuk antrean.

## Batasan
Pemanggil harus menserialisasi akses antrean dan pengelola jendela; ini bukan antrean multi-producer/multi-consumer. Belum ada pembacaan PS/2, USB HID, Bluetooth, touchscreen, interrupt, atau event loop boot. Driver dan loop kernel perlu mengubah laporan perangkat menjadi event ternormalisasi lalu memanggil dispatcher ini.

## Validasi
Workflow Phase 247 mengompilasi window manager, pointer controller, keyboard controller, dan router dengan C11 ketat. Tes mencakup antrean/batch, kondisi penuh, penghitung drop, drag jendela, shortcut maximize, dan validasi input.
