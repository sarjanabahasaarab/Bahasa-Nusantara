# Fase 360 — Kompatibilitas dan pemulihan arsip audit NAS

## Perubahan
- Menambahkan endpoint host `periksaKompatibilitasArsipAudit()`.
- Pemeriksaan berjalan di proses host, memerlukan otorisasi administrator, dan dibatasi maksimal 200 arsip per pemindaian.
- Setiap arsip dibuka menggunakan ID kunci yang tertanam pada amplop AES-256-GCM, lalu integritas isi jurnal diverifikasi.
- Arsip yang tidak dapat dibuka atau gagal diverifikasi dilaporkan sebagai bermasalah tanpa mengubah kunci aktif, jurnal, atau arsip.
- Pengaturan menampilkan jumlah arsip terverifikasi dan daftar arsip yang perlu dipulihkan.
- Menambahkan pengujian host untuk kunci tersedia dan kunci historis yang tidak tersedia.

## Keamanan dan batasan
- Material kunci tidak pernah dikirim ke renderer.
- Kegagalan membuka arsip tidak memicu penghapusan, penimpaan, atau penggantian kunci.
- Pemeriksaan ini diagnostik dan tidak dapat menciptakan kembali kunci yang hilang. Pemulihan memerlukan kunci historis yang benar dari penyimpanan rahasia atau cadangan tepercaya.
- Arsip plaintext lama tetap diperiksa integritasnya; tidak otomatis dienkripsi ulang dalam fase ini.
- Pengujian otomatis memakai penyimpanan kunci tiruan. Integrasi native nyata tetap perlu diuji pada Linux, Windows, dan macOS.
