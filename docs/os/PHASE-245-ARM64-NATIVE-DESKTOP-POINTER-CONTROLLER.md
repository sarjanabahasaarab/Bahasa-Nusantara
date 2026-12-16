# Phase 245 — Pengendali Pointer Desktop Native ARM64

Status: pengendali event pointer generik; belum terhubung ke driver mouse/touch fisik atau loop input boot.

## Kemampuan

- Menerima event gerak, tombol kiri ditekan, dan tombol kiri dilepas.
- Melakukan hit-test berdasarkan workspace.
- Memfokuskan jendela yang diklik.
- Memulai drag ketika area bilah judul diklik.
- Memindahkan jendela saat pointer bergerak dan tombol kiri masih ditahan.
- Mengakhiri capture saat tombol dilepas atau operasi pindah gagal.
- Menjepit perhitungan koordinat agar tidak mengalami overflow signed integer.

## Batasan

Modul ini adalah pengendali event, bukan driver perangkat. Ia belum membaca HID, USB, Bluetooth, touchscreen, atau PS/2 secara langsung dan belum dipanggil oleh event loop desktop. Adapter input kernel perlu meneruskan event perangkat ke API ini. Resize tepi jendela dan drag antar-workspace belum termasuk.

## Validasi

Workflow Phase 245 mengompilasi pengelola jendela dan pengendali pointer dengan C11 ketat. Pengujian memeriksa drag bilah judul, fokus, pelepasan capture, klik area isi, dan validasi tipe event. Status lulus menunggu hasil GitHub Actions.
