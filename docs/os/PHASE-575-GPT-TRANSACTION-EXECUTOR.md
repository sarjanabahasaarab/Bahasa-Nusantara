# Phase 575 — Pelaksana Transaksi Metadata GPT

## Tujuan
Menghubungkan rencana metadata GPT (Phase 573) dengan penulisan perangkat blok dan verifikasi baca-balik (Phase 574).

## Perilaku
- Memerlukan perangkat writable dengan operasi `write` dan `flush`.
- Memerlukan otorisasi destruktif eksplisit serta identitas target yang sama dengan identitas saat konfirmasi.
- Memeriksa ulang identitas target sebelum setiap langkah transaksi.
- Menyalin snapshot seluruh payload tulis secara sinkron sebelum pemeriksaan identitas asinkron pertama agar buffer `Uint8Array` milik pemanggil tidak dapat diubah selama executor menunggu backend. Backend tulis menerima salinan terpisah sehingga driver tidak dapat mengubah byte pembanding baca-balik.
- Menulis GPT cadangan, flush dan verifikasi; menulis GPT primer, flush dan verifikasi; protective MBR terakhir, flush dan verifikasi.
- Pembatalan hanya diperiksa sebelum penulisan pertama. Setelah penulisan dimulai, kegagalan membawa status `recoveryRequired` jika ada data yang sudah ditulis.
- Tidak melakukan retry otomatis dan tidak berpindah perangkat.

## Batasan keselamatan
Pemanggil wajib memegang exclusive lock perangkat dari sebelum pemeriksaan identitas hingga Promise selesai. Callback identitas harus membaca identitas perangkat aktual dari backend tepercaya, bukan nilai UI/cache. Otorisasi harus dibuat hanya setelah pengguna melihat target dan menyetujui penghapusan/penulisan ulang tabel partisi. Modul ini belum menginstal filesystem, menyalin rootfs, memasang bootloader, atau membuktikan dukungan driver fisik.

## Pengujian
Uji memori mencakup sektor 512/4096, urutan operasi, identitas target salah, pembatalan sebelum tulis, kegagalan flush setelah sebagian penulisan, penolakan perangkat read-only, mutasi payload saat pemeriksaan identitas asinkron, dan mutasi buffer oleh backend tulis. Uji memori bukan bukti kompatibilitas QEMU atau perangkat keras nyata.
