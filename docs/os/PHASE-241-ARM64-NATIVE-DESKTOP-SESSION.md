# Phase 241 — ARM64 Native Desktop Session

## Tujuan

Menyatukan framebuffer yang dipetakan oleh jalur boot dengan native compositor
wire ABI dalam satu sesi desktop yang memiliki lifecycle eksplisit.

## Implementasi

- `desktop-session-v1.c` membuka sesi hanya dari framebuffer descriptor dan
  mapping yang sudah aktif serta tervalidasi.
- Perintah gambar dikirim melalui wire ABI v1 dan diteruskan ke native
  compositor yang sama dengan pengujian sebelumnya.
- Setiap batch memeriksa ulang status mapping, kebutuhan page-table recovery,
  alamat buffer, alamat fisik, dimensi, stride, format, dan panjang buffer.
- Descriptor yang berubah atau mapping yang tidak aktif ditolak sebelum
  compositor menulis piksel.
- Penutupan sesi menonaktifkan surface dan menghapus pointer pinjaman.
- Sesi tidak mengambil alih lease dan tidak melakukan unmap; pemilik boot tetap
  bertanggung jawab atas masa hidup mapping dan serialisasi akses.

## Pengujian

Workflow strict C11 menjalankan pengujian native yang memverifikasi:
- sesi dapat dibuka dari mapping aktif;
- perintah fill-rectangle benar-benar menulis piksel ke buffer;
- mapping nonaktif atau recovery-required ditolak;
- descriptor framebuffer yang berubah ditolak;
- wire terpotong tidak menulis data;
- sesi tertutup tidak dapat digunakan kembali.

## Integrasi boot ARM64

Jalur boot kini memanggil sesi native setelah MMU aktif dan framebuffer
berhasil dipetakan. Kernel membuka sesi dengan descriptor FDT dan mapping boot yang sama, lalu
memanggil renderer adegan desktop native. Renderer menggambar wallpaper,
bilah atas/bawah, ubin aplikasi, serta teks bitmap `NUSANTARA OS` dan
`BERKAS` melalui batch wire ABI v1. Mapping tetap dimiliki jalur boot dan
tidak dilepas oleh sesi desktop.

Workflow QEMU dengan FDT framebuffer eksplisit mewajibkan sentinel
`NUSANTARA_ARM64_DESKTOP_SESSION_ACTIVE` dan
`NUSANTARA_ARM64_DESKTOP_FIRST_FRAME_PRESENTED`. Dengan demikian, CI
memverifikasi pemanggilan API dan pengiriman frame pertama pada jalur boot,
bukan hanya keberadaan simbol saat linking.

## Adegan desktop native awal

`desktop-shell-v1.c` menggambar wallpaper, bilah atas dan bawah, ubin aplikasi,
serta teks bitmap `NUSANTARA OS` dan `BERKAS` langsung ke framebuffer melalui
sesi tervalidasi. Renderer menggunakan batch wire ABI terbatas, tidak
mengalokasikan memori, dan tidak mengambil alih mapping. Pengujian C11
memeriksa piksel judul dan wallpaper; build Image ARM64 mewajibkan simbol
renderer tertaut.

## Batasan

Ini merupakan adegan desktop native awal, bukan desktop lengkap. Belum ada
window manager interaktif aktif, ikon aplikasi yang dapat diklik, input
mouse/keyboard, scheduler, event loop, login manager, atau aplikasi pengguna. QEMU membuktikan
jalur framebuffer virtual yang diuji; sertifikasi perangkat fisik tetap
terpisah.


## Koreksi validasi renderer

Pemeriksaan piksel teks menggunakan warna aktual renderer (`RGB 245, 249, 255`),
bukan putih murni. Pesan sentinel dan diagnostik pada jalur boot menggunakan
akhiran baris CRLF yang benar agar mudah dikenali oleh pemeriksa QEMU.
