# Komponen 19 — Installer, partisi dan pemulihan

## Status awal
**IMPLEMENTASI PARSIAL — belum terbukti sebagai installer end-to-end.**

## Tanggung jawab
Pemilihan disk, konfirmasi operasi destruktif, layout GPT/EFI/BIOS, pembuatan filesystem, pemasangan root filesystem, konfigurasi bootloader, rollback dan recovery.

## Area repository untuk diaudit
- `docs/os/PHASE-571-GPT-INSTALL-LAYOUT.md`
- `docs/os/PHASE-575-GPT-TRANSACTION-EXECUTOR.md`
- Fase GPT 571–589 dan implementasi BlockDevice terkait.

Planner layout dan penulis metadata GPT bukan installer lengkap. Audit harus menemukan jalur nyata untuk format filesystem, salin rootfs, pasang bootloader, verifikasi hasil dan boot mandiri.

## Dependensi
Storage, filesystem, boot chain, keamanan, layanan sistem.

## Kontrak integrasi
- Semua operasi disk memakai identitas perangkat stabil, kapasitas dan ukuran sektor yang dibaca ulang.
- Target disk harus dipilih eksplisit dan ditampilkan dengan model/kapasitas/identitas.
- Operasi destruktif memerlukan otorisasi eksplisit; tidak boleh ada fallback ke disk lain.
- Tulis metadata memakai transaksi, flush, readback, dan mekanisme pemulihan.
- Sediakan mode dry-run dan disk virtual khusus untuk tes.

## Kriteria penerimaan
Installer menyiapkan disk target, filesystem, rootfs dan bootloader; verifikasi baca-balik; media instalasi dapat dilepas; mesin boot dari disk hasil instalasi; data tetap ada setelah restart; rollback dan recovery dapat diuji.

## Pengujian minimum
1. Layout GPT BIOS/UEFI dan batas ukuran sektor.
2. Tolak disk ambigu, disk hilang, ukuran berubah, dan target sistem host.
3. Simulasikan write failure di setiap tahapan transaksi.
4. Install ke disk virtual kosong, reboot dari disk virtual, uji persistensi.
5. Uji recovery setelah interupsi daya yang disimulasikan.

## Bukti wajib
Path kode, commit, perintah tes, log, image disk uji, hasil boot-from-disk, dan batas perangkat yang didukung.

## Riwayat
Dokumen ini menetapkan kontrak; belum menyatakan installer produksi selesai.