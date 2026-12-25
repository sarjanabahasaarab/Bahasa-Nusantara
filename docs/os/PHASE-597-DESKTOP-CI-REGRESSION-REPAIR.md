# Phase 597 — Pemulihan CI desktop setelah integrasi pengaturan

## Temuan audit
Pemeriksaan workflow setelah PR audio mute digabungkan menunjukkan dua regresi TypeScript yang memblokir lint:
1. Ekspresi filter kategori di `PusatPengaturan.tsx` menutup callback filter terlalu awal.
2. Regex validasi alamat pada satu baris JSX di `NusantaraDesktop.tsx` memiliki escaping yang tidak valid.

Tes aplikasi bawaan juga menggunakan mock host yang tidak memenuhi kontrak minimum `bacaAsosiasi` dan `aturAsosiasi`, sehingga pengujian timeout justru menguji jalur host tidak tersedia.

## Perbaikan
- Perbaiki grouping ekspresi filter agar kondisi pencarian dan filter kapabilitas berada di dalam callback.
- Perbaiki regex URL di komponen browser desktop.
- Lengkapi mock timeout dengan seluruh metode wajib host.
- Tidak mengubah perilaku fitur aplikasi bawaan produksi.

## Validasi
Wajib menjalankan ulang TypeScript lint, tes aplikasi bawaan, desktop shell, dan native host. Perubahan ini dibuat sebagai PR terpisah agar tidak bercampur dengan pengembangan fitur baru.
