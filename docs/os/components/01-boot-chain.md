# Komponen 01 — Bootloader dan rantai boot

## Status awal
**IMPLEMENTASI BELUM DIAUDIT ULANG PER BERKAS.** Daftar area kode di bawah adalah titik awal penelusuran, bukan bukti bahwa seluruh fungsi telah selesai.

## Tanggung jawab
Memilih dan memulai kernel melalui BIOS/UEFI yang dinyatakan didukung; memvalidasi handoff, konfigurasi boot, timeout, log, dan jalur pemulihan.

## Area repository untuk diaudit
scripts/make-iso; docs/os/PHASE-520-PC-ISO-RELEASE.md; docs/os/bootloader.md

Sebelum menulis kode baru, petakan fungsi, file, tes, dan dependensi yang sudah tersedia. Pertahankan implementasi yang benar; perbaiki atau satukan yang tumpang tindih setelah seluruh pemakai dan tes teridentifikasi.

## Dependensi komponen
Kernel, firmware, ISO builder.

## Kontrak integrasi
- Sediakan antarmuka yang eksplisit, terversi bila kontrak lintas modul berubah.
- Validasi semua input, ukuran, alamat, identitas, status, dan hak akses pada batas modul.
- Kegagalan harus mengembalikan status/error yang terdokumentasi; jangan diam-diam berpura-pura berhasil.
- Hindari ketergantungan siklik. Arah dependensi harus mengikuti urutan pada `docs/os/components/README.md`.
- Adapter host untuk pengembangan harus dipisahkan dari implementasi native NUSANTARA OS.

## Kriteria penerimaan
Kernel ELF tervalidasi; entri BIOS/UEFI tidak saling menimpa; boot menghasilkan sentinel; kegagalan memberi diagnostik dan opsi pemulihan.

## Rencana pengujian minimum
1. Uji unit untuk kondisi normal, batas nilai, input rusak, dan kegagalan resource.
2. Uji integrasi dengan komponen prasyarat menggunakan mock/fake hanya untuk kontrak yang memang dapat disimulasikan.
3. Uji regresi pada jalur yang sudah ada sebelum perubahan.
4. Uji QEMU untuk perilaku boot/perangkat virtual yang relevan.
5. Uji perangkat fisik untuk klaim dukungan hardware; catat model, revisi firmware, ID perangkat, log, dan keterbatasan.

## Bukti yang wajib dicatat
- Path kode dan commit/PR.
- Perintah tes dan hasil CI.
- Log/artifact yang relevan.
- Konfigurasi QEMU atau identitas perangkat fisik.
- Bug terbuka, risiko, dan batas dukungan.

## Riwayat perubahan
Belum ada implementasi baru yang diklaim oleh dokumen ini.