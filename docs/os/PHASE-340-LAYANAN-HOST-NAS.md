# Fase 340 — Layanan host untuk operasi paket NAS

## Tujuan

Memindahkan otoritas pemasangan dan penghapusan .NAS ke sisi host tepercaya. Renderer hanya menerima token pratinjau dan metadata yang dinormalisasi; renderer tidak menentukan jalur instalasi atau lokasi trust store.

## Yang ditambahkan

- src/paket/nas-host-service.ts: orkestrator API host window.nusantaraNative.nas versi 1.
- Pemilihan paket harus melalui dialog native milik host.
- Token pratinjau acak, berumur pendek, sekali pakai, dibatasi jumlahnya, dan tidak mengungkap jalur filesystem kepada renderer.
- Pemeriksaan wajib: tanda tangan Ed25519 valid, penerbit tepercaya, target/ABI kompatibel, metadata dan izin valid.
- Pemasangan/penghapusan memerlukan otorisasi administrator host.
- Penghapusan mencari ID di inventaris host; renderer tidak dapat mengirim jalur direktori.
- Audit operasi harus berhasil dicatat; kegagalan audit menghentikan operasi.
- Token dikonsumsi sebelum operasi istimewa untuk mencegah replay.

## Kontrak integrasi host

Host membuat layanan dengan menyuntikkan MesinPaketHostNAS dan OtorisasiHostNAS, lalu mengekspos hasilnya sebagai window.nusantaraNative.nas. Mesin host wajib menghubungkan fungsi ke core yang sudah ada: periksaPaketNAS, pasangPaketNAS, daftarAplikasiNAS, dan hapusPaketNAS, menggunakan direktori aplikasi tetap serta trust store lokal yang dilindungi.

Host harus mengulang pemeriksaan tanda tangan, trust store, kompatibilitas, integritas, dan izin tepat sebelum ekstraksi. UI tidak boleh menjadi sumber otoritas keamanan.

## Batas implementasi yang jujur

Repositori memiliki core paket NAS dan kontrak host, tetapi belum memiliki daemon/proses desktop native yang menyediakan pemilih berkas, otorisasi administrator, direktori instalasi terlindungi, serta audit persisten. Fase ini menambahkan orkestrator host yang dapat diuji dan kontrak integrasinya; pemasangan nyata di perangkat belum aktif sampai host native menghubungkan dependensi tersebut. Tidak ada klaim bahwa .NAS kini bisa dipasang dari browser biasa.

## Pengujian

npm run test:desktop-nas-host-v340 menguji token sekali pakai/kedaluwarsa, penerbit tidak tepercaya, izin, persetujuan administrator, inventaris untuk uninstall, pembatalan dialog, dan audit.
