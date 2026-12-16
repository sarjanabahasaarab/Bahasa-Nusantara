# Fase 412 — Pengikatan kunci penerbit dengan Trust Store

## Kontrak berkas kunci
- Nama kunci harus tepat: `<penerbitId>--<kunciId>.pub`.
- Isi berkas adalah 32 byte kunci publik Ed25519 mentah.
- Direktori trust store dan berkas kunci harus dimiliki UID yang diharapkan (produksi: root/UID 0).
- Direktori harus berupa direktori nyata, bukan symlink, dan tidak writable oleh group/others.
- Kunci harus berkas reguler, bukan symlink, berukuran tepat 32 byte, dan tidak writable oleh group/others.
- Pembacaan menggunakan `openat`, `O_NOFOLLOW`, `fstat`, pembacaan 33 byte untuk menolak data berlebih, serta pemeriksaan metadata sebelum/sesudah baca.

## Integrasi verifikasi
`nusantara_manifest_paket_verifikasi_linux` mengambil identitas penerbit dan ID kunci dari manifest, memuat hanya berkas yang namanya cocok, lalu memanggil verifikator Fase 411 untuk memeriksa tanda tangan byte manifest dan hash/ukuran paket. Kunci tidak dikirim ke renderer.

## Batas keamanan
Ini menyediakan primitive native untuk resolusi kunci, bukan alur pemasangan lengkap. Fungsi belum dipanggil dari bridge NAS atau pemilih berkas manifest/tanda tangan/paket. Belum ada metadata masa berlaku/pencabutan kunci, pemetaan publisher terpisah dari nama berkas, kebijakan rotasi, maupun provisioning kunci. Operasi pemasangan/penghapusan tetap ditolak.
