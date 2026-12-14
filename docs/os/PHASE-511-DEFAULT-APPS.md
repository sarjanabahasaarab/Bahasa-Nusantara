# Fase 511 — Aplikasi Bawaan dan Asosiasi Berkas

- Menambahkan kontrak host native untuk membaca dan mengatur asosiasi jenis berkas/protokol.
- Mendukung kategori web, teks, dokumen, gambar, audio, video, HTML lokal, `.nusantara`, dan paket `.nas`.
- Validasi daftar jenis yang diizinkan, ID aplikasi, respons host, jumlah entri, dan duplikasi.
- Halaman Pengaturan menampilkan asosiasi aktual dari host; perubahan selalu diikuti pembacaan ulang.
- Tanpa host native, kontrol tidak tersedia dan aplikasi bawaan tidak ditebak.

## Batasan
UI saat ini meminta ID aplikasi; dialog pemilih aplikasi native menjadi integrasi lanjutan. Host wajib memverifikasi aplikasi terpasang, kompatibilitas format, izin pengguna, dan menyimpan asosiasi secara atomik. Pengaitan ekstensi tidak berarti runtime untuk semua format sudah tersedia.

## Pengujian
`npx tsx pengujian/desktop/uji_aplikasi_bawaan_fase511.ts`, lint, dan build.
