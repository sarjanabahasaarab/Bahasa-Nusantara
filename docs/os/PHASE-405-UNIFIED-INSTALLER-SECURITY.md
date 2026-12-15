# Fase 405 — kontrak keamanan mesin pemasangan terpadu

## Tujuan
Menyatukan kebijakan kelayakan pemasangan berbagai format ke satu gerbang keamanan, tanpa menganggap identifikasi format sebagai izin eksekusi.

## Cakupan
- Memetakan format paket ke platform asal: Linux (DEB/RPM/Flatpak/Snap/AppImage), Windows (EXE/MSI), macOS (DMG/PKG), Android (APK/AAB), dan NUSANTARA OS (NAS).
- Memastikan target paket sama dengan platform host.
- Memvalidasi bentuk metadata, ukuran paket, dan format SHA-256.
- Mewajibkan adapter, sumber tepercaya, verifikasi tanda tangan dan hash, pemilih berkas native, persetujuan administrator, direktori terlindungi, audit persisten, serta pemulihan.
- Menolak AAB sebagai berkas pemasangan langsung.

## Batas keamanan
Modul ini hanya mengevaluasi kontrak dan mengembalikan alasan penolakan. Modul ini tidak mengunduh, memasang, menghapus, atau menjalankan paket. Implementasi adapter per platform dan verifikasi kriptografi nyata harus dilakukan pada fase terpisah.

## Pengujian
Jalankan `npm run test:unified-installer-security-v405`.
