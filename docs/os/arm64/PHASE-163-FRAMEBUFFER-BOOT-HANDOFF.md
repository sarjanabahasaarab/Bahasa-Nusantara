# Phase 163 — Handoff Framebuffer dari FDT ke Tahap Boot Berikutnya

## Tujuan
Menyimpan descriptor simple-framebuffer yang telah divalidasi, rentang fisik page-rounded, dan klasifikasi RAM/MMIO agar tahap MMU/driver berikutnya menerima satu kontrak yang konsisten.

## Perilaku
- Status handoff membedakan framebuffer valid dan tidak tersedia.
- Publish memvalidasi ulang descriptor dengan ukuran halaman 4 KiB.
- Rentang reservasi yang diterima harus sama persis dengan hasil validasi descriptor.
- Hanya jenis RAM-backed atau Device-MMIO yang diterima.
- Publish yang gagal mengosongkan state lama agar descriptor usang tidak dipakai.
- Getter menyediakan pointer read-only ke singleton handoff boot.

## Batasan
Handoff ini hanya menyimpan metadata boot. Ia tidak memasang PTE, mengaktifkan MMU, menginisialisasi driver display, atau membuktikan output piksel. Akses singleton ditujukan untuk fase boot awal yang berjalan serial; penggunaan setelah multitasking aktif memerlukan sinkronisasi.
