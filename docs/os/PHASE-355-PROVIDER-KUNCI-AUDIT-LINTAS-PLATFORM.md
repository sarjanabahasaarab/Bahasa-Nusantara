# Fase 355 — Provider Kunci Audit NAS Lintas Platform

## Tujuan
Menyediakan satu titik pemilihan provider kunci arsip audit NAS berdasarkan platform executable host.

## Implementasi
- Linux memilih adapter Secret Service (secret-tool).
- Windows memilih adapter Credential Manager hanya jika binding native host tersedia.
- macOS memilih adapter Keychain hanya jika binding native host tersedia.
- Platform lain menghasilkan status tidak_didukung.
- Pemeriksaan kesiapan melakukan lookup kunci aktif, memvalidasi ID dan panjang AES-256, lalu membersihkan salinan kunci uji.
- Tidak ada fallback plaintext, berkas, environment variable, atau penyimpanan memori.

## Status
- siap: provider terkonfigurasi dan lookup kunci aktif berhasil.
- binding_tidak_tersedia: adapter native wajib belum diinjeksi.
- keychain_tidak_dapat_diakses: lookup gagal, item tidak ada, atau material tidak valid.
- tidak_didukung: platform tidak memiliki adapter.

## Batasan
Status siap hanya membuktikan akses ke penyimpanan kunci dari proses host saat pemeriksaan berlangsung. Host tetap harus menginjeksi binding native Windows/macOS dan menyediakan Secret Service aktif di Linux. Uji otomatis memakai adapter tiruan; pengujian perangkat nyata per OS tetap diperlukan.

## Pengujian
Jalankan npm run test:desktop-nas-audit-key-provider-platform-v355.
