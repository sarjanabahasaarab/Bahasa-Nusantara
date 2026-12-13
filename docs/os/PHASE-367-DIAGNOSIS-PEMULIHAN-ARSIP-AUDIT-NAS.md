# Fase 367 — Diagnosis Pemulihan Arsip Audit NAS

Fase ini menambahkan diagnosis **read-only** untuk membantu administrator menemukan arsip audit yang masih dapat dipulihkan.

## Status diagnosis
- `siap_dipulihkan`: berkas terbaca, kunci tersedia bila terenkripsi, dan verifikasi integritas berhasil.
- `kunci_tidak_tersedia`: arsip terenkripsi menunjuk kunci yang tidak tersedia dari penyimpanan rahasia OS.
- `integritas_gagal`: identitas kunci, dekripsi, format, atau rantai integritas gagal.
- `tidak_dapat_diperiksa`: host tidak dapat membaca berkas arsip.

## Batas keamanan
Diagnosis memerlukan otorisasi administrator dan dibatasi maksimal 200 arsip. Operasi ini tidak mengubah jurnal, tidak menghapus arsip, tidak menulis kunci, dan tidak mengubah kunci aktif. Pemulihan aktual tetap merupakan alur terpisah yang memerlukan persetujuan native.

## Integrasi native
Executable host tetap wajib menyediakan penyimpanan arsip privat, provider keychain/secret-store OS, dan pemeriksaan otorisasi native. Pengujian otomatis menggunakan dependensi tiruan; belum menjadi sertifikasi perangkat Linux, Windows, atau macOS.
