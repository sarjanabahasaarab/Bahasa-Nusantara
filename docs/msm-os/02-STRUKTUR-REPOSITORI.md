# Struktur Repositori Target MSM OS

Dokumen ini menetapkan struktur tujuan, bukan instruksi untuk memindahkan semua berkas sekaligus. Repositori saat ini sudah memiliki struktur besar dan kontribusi aktif; perubahan dilakukan bertahap setelah pemetaan dependensi.

## 1. Prinsip penataan

- Pertahankan riwayat Git dan lokasi berkas yang masih digunakan.
- Jangan memindahkan atau menghapus berkas sebelum seluruh import, workflow, dokumentasi, contoh, dan artefak ditelusuri.
- Pisahkan spesifikasi, kode produksi, uji, perkakas, dan artefak.
- Pisahkan kernel native dari simulator/model ruang pengguna.
- Nama direktori dan dokumentasi yang ditujukan kepada pengguna mengutamakan Bahasa Indonesia.
- Nama simbol ABI, file format standar, dan identifier interoperabilitas boleh mengikuti standar teknis.

## 2. Struktur tujuan

```text
msm-os/
├── README.md
├── KONSTITUSI.md
├── LISENSI
├── PERUBAHAN.md
├── PETA-JALAN.md
├── .github/
│   ├── workflows/
│   ├── ISSUE_TEMPLATE/
│   └── PULL_REQUEST_TEMPLATE.md
├── spesifikasi/
│   ├── arsitektur/
│   ├── kernel/
│   ├── bahasa/
│   ├── abi/
│   ├── format-berkas/
│   ├── keamanan/
│   └── kompatibilitas/
├── kernel/
│   ├── inti/
│   ├── arsitektur/
│   │   ├── x86_64/
│   │   └── arm64/
│   ├── boot/
│   ├── memori/
│   ├── interupsi/
│   ├── proses/
│   ├── penjadwal/
│   ├── panggilan-sistem/
│   ├── driver/
│   ├── sistem-berkas/
│   └── diagnostik/
├── bahasa-msm/
│   ├── spesifikasi/
│   ├── lexer/
│   ├── parser/
│   ├── ast/
│   ├── tipe/
│   ├── interpreter/
│   ├── ir/
│   ├── backend/
│   ├── runtime/
│   └── pustaka-standar/
├── layanan/
│   ├── init/
│   ├── berkas/
│   ├── jaringan/
│   ├── akun/
│   ├── grafis/
│   ├── audio/
│   ├── paket/
│   └── pembaruan/
├── antarmuka/
│   ├── desktop/
│   ├── toolkit/
│   ├── msm-visual/
│   └── aksesibilitas/
├── kompatibilitas/
│   ├── windows/
│   ├── linux/
│   ├── android/
│   └── macos/
├── aplikasi/
│   ├── pengaturan/
│   ├── pengelola-berkas/
│   ├── terminal/
│   └── contoh/
├── perkakas/
│   ├── pembangun/
│   ├── pengemas/
│   ├── debugger/
│   └── pengujian/
├── pengujian/
│   ├── unit/
│   ├── integrasi/
│   ├── kernel/
│   ├── qemu/
│   ├── keamanan/
│   └── perangkat-fisik/
├── dokumen/
├── contoh/
└── artefak/
    ├── laporan/
    └── rilis/
```

## 3. Pemetaan dengan repositori yang ada

Repositori kerja saat ini bernama `Bahasa-Nusantara`. Sebelum migrasi, lakukan inventaris:
- `src/lexer`, `src/parser`, `src/interpreter`, `src/compiler`: kandidat pemetaan bahasa/toolchain; jangan diganti nama sebelum API dan test stabil.
- `src/runtime/os`, `os-mandiri/`, `native/`: audit apakah berisi model, kontrak, kode native, atau artefak build; jangan menganggap semuanya kernel produksi.
- `pengujian/`: pertahankan struktur uji dan tautkan setiap tes ke subsistem.
- `docs/os/`, `docs/compiler/`, `dokumentasi/`: sumber dokumentasi lama yang harus dipetakan, bukan diduplikasi tanpa alasan.
- `.github/workflows/`: workflow yang sudah ada harus dipertahankan sampai pemiliknya menyetujui penggabungan atau penggantian.
- `artifacts/`: tandai apakah artefak historis, hasil CI terbaru, atau keluaran yang dapat dibangun ulang.

## 4. Aturan migrasi

1. Buat peta sumber-ke-tujuan dengan kolom status, pemilik subsistem, import, workflow, dan bukti uji.
2. Migrasikan satu subsistem per Pull Request.
3. Gunakan jalur alias atau pembungkus sementara bila diperlukan untuk menjaga kompatibilitas.
4. Jalankan seluruh tes yang terdampak sebelum dan sesudah pemindahan.
5. Jangan hapus jalur lama sampai tidak ada referensi dan seluruh konsumen berhasil dimigrasikan.
6. Perubahan struktur harus dapat ditinjau dan dibatalkan.
