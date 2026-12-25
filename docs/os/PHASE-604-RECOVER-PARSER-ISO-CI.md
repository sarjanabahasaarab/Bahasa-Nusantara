# Phase 604 — Pemulihan CI parser Indonesia dan uji ISO

## Temuan CI
- Parser Phase 603 gagal TypeScript karena deklarasi pemilihan nama perintah tersimpan dengan karakter literal "\\n" pada satu baris, bukan pemisah baris kode.
- Uji hardening ISO Phase 520 memakai variabel `STAGING_DIR` yang tidak pernah diekspor oleh skrip produksi. Skrip menerima direktori staging sebagai argumen ketiga `grub-mkrescue`, yaitu `ISO_DIR`.

## Perbaikan
- Pulihkan deklarasi TypeScript menjadi blok kode normal.
- Ubah mock `grub-mkrescue` untuk memvalidasi bahwa argumen direktori staging benar-benar direktori, lalu tetap memeriksa isi ISO staging.
- Tidak mengubah skrip produksi pembuat ISO karena kontrak argumennya sudah benar.

## Validasi
Perlu menjalankan lint TypeScript, tes parser shell, tes dispatcher VFS, tes branding ISO dan hardening ISO pada CI.
