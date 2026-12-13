# Fase 371 — Kontrak Konfirmasi Native Pemulihan Arsip Audit

## Tujuan
Menyediakan adapter teruji antara host NAS dan dialog konfirmasi modal native untuk pemulihan arsip audit. Renderer tidak boleh membuat keputusan keamanan atau memasok implementasi dialog.

## Kontrak
- Host memvalidasi nama arsip, SHA-256, ukuran byte, dan status enkripsi sebelum menampilkan dialog.
- Dialog menampilkan seluruh rincian tersebut, tombol **Pulihkan arsip** dan **Batal**, serta penanda tindakan berisiko.
- Hanya hasil boolean `true` yang berarti setuju. Pembatalan, nilai lain, input tidak valid, dan exception berarti ditolak.
- Callback hasil adapter dapat dipasang sebagai `konfirmasiPemulihanArsipAuditNative` pada `DependensiHostPaketNAS`.
- Host tetap harus memverifikasi ulang hash/ukuran setelah dialog ditutup dan sebelum menulis jurnal.

## Batas implementasi
Fase ini menambahkan kontrak dan adapter TypeScript yang dapat diuji. Ini **belum** memasang dialog native ke executable desktop Windows/Linux/macOS. Executable host masih wajib menyediakan `tampilkanDialog` melalui API dialog modal OS (misalnya Win32, GTK, atau Cocoa), menghubungkannya pada bootstrap host, dan menguji perilaku pada OS sasaran. Tidak ada fallback ke `window.confirm` atau dialog HTML renderer.

## Pengujian
`npm run test:desktop-nas-native-confirmation-v371` memeriksa validasi payload, isi rincian dialog, persetujuan, pembatalan, dan kegagalan dialog dengan adapter tiruan. Tes ini bukan sertifikasi native.
