# Integrasi Status Keamanan Perangkat ke Bridge NAS — Fase 424

Status: **endpoint status keamanan read-only tersedia; bukan gerbang otorisasi instalasi**.

## Perubahan

Bridge Android NAS menyediakan metode `bacaStatusKeamananPerangkat()` yang dapat dibaca oleh NAS Security Center melalui WebView tepercaya. Respons JSON memuat:

- `strongBoxFeatureAdvertised`: apakah Android mengiklankan fitur StrongBox KeyStore;
- `counterReadSuccessful` dan `counterStatus`: hasil pembacaan provider counter;
- `observedGeneration`: hanya berisi angka jika pembacaan berhasil, selain itu `null`;
- `antiRollbackReady`: selalu `false`;
- `status`: penanda bahwa laporan hanya inventaris dan anti-rollback belum diverifikasi.

Saat ini bridge sengaja menggunakan `UnavailableRootGenerationCounter`. Karena itu status counter yang diharapkan adalah `UNAVAILABLE`, dan generasi tidak ditampilkan.

## Batas keamanan

- Endpoint hanya membaca dan melaporkan status; tidak mengubah counter.
- Endpoint tidak memberikan izin memasang/menghapus aplikasi, mempercayai penerbit, atau merotasi kunci root.
- Operasi pemasangan NAS tetap memakai verifikasi tanda tangan, trust store, target/ABI, integritas berkas, persetujuan native, dan jurnal transaksi yang sudah ada.
- Tidak ada klaim bahwa StrongBox menyediakan counter monotonik atau proteksi anti-rollback.
- Metode pemasangan tetap tidak diekspos sebagai `@JavascriptInterface`; WebView hanya memperoleh endpoint status baca-saja.

## Pengujian

Uji JVM memeriksa serialisasi JSON untuk counter tidak tersedia dan pembacaan sukses, memastikan generasi disembunyikan saat gagal serta `antiRollbackReady` tetap `false`. Uji bridge memeriksa endpoint status diekspos tetapi metode pemasangan tetap tidak terekspos ke JavaScript.

Pengujian ini belum menggantikan validasi pada perangkat Android fisik maupun audit backend hardware.
