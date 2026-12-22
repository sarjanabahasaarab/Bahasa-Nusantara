# Komponen 09 — Sistem berkas persisten

## Status awal
**IMPLEMENTASI BELUM DIAUDIT ULANG PER BERKAS.** Daftar area kode di bawah adalah titik awal penelusuran, bukan bukti bahwa seluruh fungsi telah selesai.

## Tanggung jawab
VFS, filesystem native, mount, metadata, journal, permission, fsck/recovery dan persistensi lintas reboot.

## Area repository untuk diaudit
src/runtime/os; fase syscall VFS 523–529; file manager

Sebelum menulis kode baru, petakan fungsi, file, tes, dan dependensi yang sudah tersedia. Pertahankan implementasi yang benar; perbaiki atau satukan yang tumpang tindih setelah seluruh pemakai dan tes teridentifikasi.

## Dependensi komponen
Storage, memori, proses, keamanan.

## Kontrak integrasi
- Sediakan antarmuka yang eksplisit, terversi bila kontrak lintas modul berubah.
- Validasi semua input, ukuran, alamat, identitas, status, dan hak akses pada batas modul.
- Kegagalan harus mengembalikan status/error yang terdokumentasi; jangan diam-diam berpura-pura berhasil.
- Hindari ketergantungan siklik. Arah dependensi harus mengikuti urutan pada `docs/os/components/README.md`.
- Adapter host untuk pengembangan harus dipisahkan dari implementasi native NUSANTARA OS.

## Kriteria penerimaan
Create/read/write/rename/delete konsisten; crash recovery; permission ditegakkan; data bertahan setelah reboot.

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