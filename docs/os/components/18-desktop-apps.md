# Komponen 18 — Desktop dan aplikasi bawaan

## Status awal
**IMPLEMENTASI BELUM DIAUDIT ULANG PER BERKAS.** Daftar area kode di bawah adalah titik awal penelusuran, bukan bukti bahwa seluruh fungsi telah selesai.

## Tanggung jawab
Login/session, shell, file manager, settings, terminal, aplikasi inti dan backend native.

## Area repository untuk diaudit
src/desktop; src/runtime/os/arch desktop

Sebelum menulis kode baru, petakan fungsi, file, tes, dan dependensi yang sudah tersedia. Pertahankan implementasi yang benar; perbaiki atau satukan yang tumpang tindih setelah seluruh pemakai dan tes teridentifikasi.

## Dependensi komponen
Grafis, input, proses, filesystem, IPC.

## Kontrak integrasi
- Sediakan antarmuka yang eksplisit, terversi bila kontrak lintas modul berubah.
- Validasi semua input, ukuran, alamat, identitas, status, dan hak akses pada batas modul.
- Kegagalan harus mengembalikan status/error yang terdokumentasi; jangan diam-diam berpura-pura berhasil.
- Hindari ketergantungan siklik. Arah dependensi harus mengikuti urutan pada `docs/os/components/README.md`.
- Adapter host untuk pengembangan harus dipisahkan dari implementasi native NUSANTARA OS.

## Kriteria penerimaan
Aplikasi inti berjalan di sesi OS; aksi UI punya backend nyata atau status tidak tersedia; crash terisolasi.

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