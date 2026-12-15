# Fase 414 — Tanda tangan root metadata untuk kebijakan trust store

## Format trust store
Direktori trust store Linux sekarang memerlukan tiga artefak untuk kebijakan penerbit:

- `root-metadata.pub`: 32 byte kunci publik Ed25519 root metadata.
- `<penerbitId>--<kunciId>.policy`: byte JSON kebijakan asli.
- `<penerbitId>--<kunciId>.policy.sig`: 64 byte tanda tangan Ed25519 atas byte kebijakan persis seperti disimpan.

Kunci root dan tanda tangan dibaca relatif terhadap descriptor direktori dengan `openat`, `O_NOFOLLOW`, dan `O_NONBLOCK`. Setiap berkas harus reguler, dimiliki UID yang diharapkan, memiliki izin tanpa akses tulis group/others, ukuran tepat, serta metadata stabil selama pembacaan.

## Aturan verifikasi

1. Baca root public key dan signature dari trust store terlindungi.
2. Verifikasi tanda tangan Ed25519 terhadap byte mentah kebijakan sebelum mem-parsing JSON.
3. Hanya setelah tanda tangan sah, validasi format, penerbit, ID kunci, status, dan interval waktu Fase 413.
4. Kegagalan membaca artefak atau verifikasi tanda tangan menghasilkan penolakan (fail-closed).

## Provisioning dan batas keamanan

- `root-metadata.pub` adalah trust anchor yang harus dipasang oleh image OS atau mekanisme provisioning tepercaya; jangan mengunduh atau mempercayai kunci root dari sumber yang sama dengan paket yang sedang diperiksa.
- Private root metadata key tidak disimpan di repositori dan harus disimpan offline/HSM oleh pengelola rilis.
- Fase ini menyediakan verifikasi dan fixture uji dengan root key sementara; belum menyediakan proses produksi untuk membuat, memasang, mengganti, atau mencabut root key.
- Proteksi filesystem tidak melindungi dari kompromi UID 0. Penguatan dengan secure boot, TPM/HSM, rollback protection, dan rotasi root bertingkat masih diperlukan.
- Verifikasi kebijakan belum dihubungkan ke bridge NAS atau UI Pengaturan. Operasi install/uninstall tetap terkunci.

## Pengujian
Uji native membuat root key sementara, menandatangani kebijakan, menerima tanda tangan sah, menolak tanda tangan yang diubah, dan tetap memeriksa masa berlaku/pencabutan Fase 413.
