# Fase 361 — Cadangan dan Pemulihan Kunci Arsip Audit NAS

## Tujuan
Menyediakan cadangan portabel yang hanya menyimpan material kunci dalam bentuk terenkripsi, tanpa menaruh rahasia di renderer, berkas konfigurasi biasa, atau log.

## Rancangan
- Derivasi kunci dari kata sandi memakai scrypt (N=32768, r=8, p=1).
- Enkripsi AES-256-GCM dengan salt 16 byte, IV 12 byte, dan tag autentikasi 16 byte.
- ID kunci diikat ke AAD sehingga identitas tidak dapat diganti tanpa menggagalkan autentikasi.
- Ukuran bundle dibatasi 16 KiB; format dan base64 divalidasi ketat.
- Pemulihan memakai operasi create-only, membaca ulang dan membandingkan material, lalu menghapus buffer sementara.
- Kunci hasil pemulihan tetap nonaktif. Aktivasi dilakukan melalui alur admin terpisah setelah pengguna memeriksa arsip terkait.

## Batasan
- Kata sandi pemulihan tidak dapat dipulihkan jika hilang. Simpan cadangan di media aman terpisah.
- Cadangan tidak menggantikan backup arsip audit.
- Adapter native keychain tetap wajib disediakan executable host.
- Modul ini tidak menyediakan pengiriman cloud, pencetakan rahasia, atau ekspor material kunci terbuka.
- Pengujian menggunakan penyimpanan tiruan; sertifikasi native tiap OS dilakukan terpisah.

## Pengujian
Jalankan `npm run test:desktop-nas-audit-key-backup-v361`.
