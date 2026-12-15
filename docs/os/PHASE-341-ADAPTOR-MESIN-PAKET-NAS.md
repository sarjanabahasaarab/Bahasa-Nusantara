# Fase 341 — adaptor mesin paket NAS ke layanan host

Fase ini menyediakan `buatMesinPaketNASHost`, adaptor konkret antara orkestrator `buatLayananHostNAS` dan mesin paket yang sudah ada.

## Integrasi

- Verifikasi arsip menggunakan `periksaPaketNAS` dan hanya menerima kunci berstatus `tepercaya` pada trust store host.
- Pemasangan mengulang pemeriksaan signature, penerbit, target, ABI, dan ukuran sebelum memanggil core `pasangPaketNAS`.
- Inventaris dan penghapusan memakai `daftarAplikasiNAS` serta `hapusPaketNAS`.
- Tujuan instalasi diturunkan dari direktori aplikasi tetap host dan ID manifest, bukan dari renderer.
- Pemilihan berkas disediakan oleh dialog native melalui dependensi `pilihBerkasNative`.

## Batas implementasi

Adaptor ini belum membuat daemon, dialog native, ACL filesystem, otorisasi administrator, atau audit persisten. Proses host harus menyuntikkan dialog native, melindungi direktori aplikasi dan trust store dengan izin OS, lalu menggabungkan adaptor ini dengan `buatLayananHostNAS` dan otorisasi/audit host. Pemasangan nyata di perangkat belum dapat diklaim sebelum integrasi proses host native dan pengujian perangkat.
