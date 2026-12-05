# Phase 225 — Pengelola Jendela Desktop NUSANTARA

Phase ini menambahkan pengelola jendela inti yang tidak bergantung pada backend tertentu.

## Kapabilitas
- Membuka dan mendaftarkan jendela.
- Fokus terpusat dan urutan-z.
- Minimalkan, maksimalkan, pulihkan, tutup dengan hook sebelum tutup.
- Memindahkan dan mengubah ukuran jendela dengan validasi nilai.
- Snapshot terurut untuk dikonsumsi renderer/compositor.
- Menyimpan geometri sebelum dimaksimalkan.

## Validasi
Workflow menjalankan instalasi dependensi, TypeScript lint, uji kontrak desktop-window-manager, dan build Vite.

## Batasan
Ini pengelola jendela di level framework TypeScript. Belum merupakan compositor native, scheduler proses, input driver, atau bukti tampilan desktop kernel di perangkat fisik. Integrasi ke compositor native adalah tahap berikutnya.


## Hardening geometri awal jendela

Pembukaan jendela kini memvalidasi dimensi, batas minimum/maksimum, dan posisi awal. Ukuran yang melebihi layar dibatasi ke area desktop; jendela tetap memenuhi batas minimum yang diminta atau ditolak bila batas minimum tidak mungkin ditampung. Posisi di luar layar dijepit sehingga setidaknya area title bar 48×32 piksel tetap dapat dijangkau. Mode tengah layar dihitung setelah ukuran final ditetapkan.

Suite Phase 225 juga menguji jendela terlalu besar, ukuran minimum, posisi di luar layar, posisi NaN, batas minimum yang melampaui layar, dan rentang minimum/maksimum yang tidak konsisten.
