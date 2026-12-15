# Fase 413 — Kebijakan siklus hidup kunci penerbit

## Berkas kebijakan
Setiap kunci `<penerbitId>--<kunciId>.pub` wajib memiliki berkas pasangan `.policy` di direktori trust store yang sama.

Contoh format JSON: `{"format":"NUSANTARA-TRUST-KEY-POLICY-V1","penerbitId":"nusantara-resmi","kunciId":"rilis-utama-1","status":"aktif","berlakuMulaiUnix":1798761600,"berlakuSampaiUnix":1830297600}`.

- `status` harus `aktif` atau `dicabut`.
- Interval berlaku memakai waktu Unix UTC dan bersifat setengah terbuka: mulai inklusif, akhir eksklusif.
- Status dicabut selalu ditolak, termasuk ketika tanggal kebijakan masih berlaku.
- Kebijakan harus cocok persis dengan penerbit dan ID kunci dalam manifest.
- Berkas kebijakan harus reguler, dimiliki UID yang diharapkan, tidak writable oleh group/others, tidak berupa symlink, maksimal 4096 byte, dan metadata stabil selama dibaca.
- Kebijakan yang hilang, rusak, tidak cocok, atau memakai status tidak dikenal ditolak (fail-closed).

## Rotasi kunci
Rotasi dilakukan dengan menerbitkan ID kunci baru dan memasang pasangan `.pub` + `.policy` baru. Kunci lama dapat tetap aktif selama periode transisi, lalu dicabut dengan mengubah status menjadi `dicabut`. Manifest harus menunjuk ID kunci yang tepat; tidak ada fallback otomatis ke kunci lain.

## Pengujian
Uji native memakai waktu tetap agar deterministik dan memeriksa kunci aktif, belum berlaku, kedaluwarsa, dicabut, serta perilaku trust store yang telah diuji pada fase sebelumnya.

## Batas keamanan
- Kebijakan ini belum ditandatangani oleh root metadata key; integritasnya bergantung pada perlindungan filesystem dan hak root.
- Belum ada layanan provisioning/rotasi/pencabutan di UI Pengaturan, mekanisme distribusi daftar pencabutan, atau audit perubahan kebijakan.
- Pemeriksaan waktu menggunakan jam sistem host. Belum ada secure clock/anti-rollback terhadap manipulasi jam.
- Fungsi verifikasi masih belum dipanggil oleh bridge NAS atau alur pemasangan.
- Tidak ada operasi install/uninstall yang dibuka oleh fase ini.
