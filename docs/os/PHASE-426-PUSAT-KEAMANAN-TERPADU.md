# Pusat Keamanan Terpadu — Fase 426

Status: **integrasi read-only melalui bridge Android; tidak memberi otorisasi keamanan**.

## Cakupan

Pusat Keamanan Pengaturan sekarang menampilkan ringkasan:
- jumlah paket NAS dalam katalog;
- paket bertanda tangan dan status kepercayaan penerbit;
- jumlah penerbit pada trust store (hanya hitungan, tanpa mengekspos kunci);
- jumlah aplikasi terpasang;
- hasil audit integritas instalasi dan temuan katalog;
- status StrongBox dan pembacaan counter generasi perangkat;
- riwayat aktivitas NAS tetap tersedia pada bagian bawah panel.

## Implementasi

Bridge Android menyediakan `bacaRingkasanPusatKeamanan()` sebagai endpoint baca-saja. Endpoint menggabungkan katalog, inventaris aplikasi terpasang, audit kesehatan aplikasi, trust store, dan laporan keamanan perangkat. Hasil hanya memuat ringkasan angka serta status; tidak memuat jalur privat, PEM, fingerprint, maupun materi kunci.

Jika salah satu sumber tidak tersedia atau gagal diverifikasi, ringkasan dikembalikan sebagai gagal dan UI tidak menyajikan data parsial sebagai status sehat. Endpoint tidak memanggil operasi tambah/cabut/rotasi penerbit dan tidak mengubah paket.

## Batas keamanan

- Penerbit terdaftar tidak otomatis membuat seluruh paket aman.
- Tanda tangan valid dan status penerbit tepercaya dinilai terpisah dari integritas file.
- StrongBox bukan bukti counter monotonik.
- `antiRollbackReady` tetap `false`.
- Endpoint tidak mengotorisasi instalasi, penghapusan, atau rotasi kunci.
- Pengujian kontrak UI tidak menggantikan uji Android fisik dan audit runtime WebView.
