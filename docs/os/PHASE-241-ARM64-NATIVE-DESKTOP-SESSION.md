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

## Batasan integrasi

Phase ini menghubungkan kontrak native framebuffer dan compositor menjadi
satu API sesi, tetapi belum dipanggil dari `boot-main.c`, belum memiliki
scheduler atau event loop desktop, dan belum membuktikan tampilan desktop di
QEMU/perangkat fisik. Pemanggil harus berasal dari jalur kernel yang telah
menyiapkan MMU, mapping, dan lifecycle surface dengan benar.
