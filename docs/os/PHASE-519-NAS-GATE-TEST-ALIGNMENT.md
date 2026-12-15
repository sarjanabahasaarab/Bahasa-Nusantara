# Fase 519 — penyelarasan tes gerbang keamanan NAS

## Temuan
Setelah kontrak commit atomik Fase 518 digabungkan, dua suite kesiapan host masih memakai fixture API lama (`pasang`) dan sembilan kapabilitas. Karena host lama kini sengaja ditolak, tes lama gagal pada pemeriksaan kesiapan.

## Perbaikan
- Tes layanan Fase 339, fixture Fase 515, dan Fase 400 menggunakan API host baru: `periksaDependensi` dan `pasangDenganValidasiDependensi`.
- Fixture kemampuan lengkap menambahkan `validasiDependensiSaatCommit`.
- Pemeriksaan negatif tetap menguji setiap kapabilitas agar satu kontrol yang tidak tersedia selalu mengunci operasi.

## Batas
Ini memperbaiki kesesuaian tes dengan kontrak keamanan baru. Ini bukan implementasi backend native; host nyata tetap harus menyediakan transaksi atomik sebelum pemasangan NAS dapat dibuka.

## Validasi
- `npx tsx pengujian/desktop/uji_operasi_paket_nas_fase339.ts`
- `npx tsx pengujian/desktop/uji_transaksi_pemasangan_nas_fase515.ts`
- `npx tsx pengujian/desktop/uji_kesiapan_operasi_nas_fase400.ts`
- `npx tsx pengujian/desktop/uji_pemeriksaan_dependensi_nas_fase516.ts`
- `npm run lint`
- `npm run build`
