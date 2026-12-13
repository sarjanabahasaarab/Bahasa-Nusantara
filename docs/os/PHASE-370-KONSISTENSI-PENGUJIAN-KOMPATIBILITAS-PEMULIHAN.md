# Fase 370 — Konsistensi pengujian kompatibilitas pemulihan arsip

## Temuan
Workflow Desktop Shell gagal pada pengujian integrasi Fase 360, bukan pada pemeriksaan hash Fase 368. Sejak pemulihan diperketat agar wajib meminta persetujuan native, fixture Fase 360 belum menyediakan callback konfirmasi. Host menolak pemulihan dengan benar (fail-closed), tetapi fixture lama masih mengharapkan pemulihan berhasil.

## Perbaikan
- Fixture Fase 360 sekarang menyediakan callback konfirmasi native tiruan.
- Callback memvalidasi bahwa payload konfirmasi membawa SHA-256 64 karakter heksadesimal dan ukuran arsip positif.
- Callback menyetujui pemulihan dalam skenario kompatibilitas normal.
- Pengujian penolakan dan pembatalan tetap dilakukan oleh pengujian khusus Fase 347.

## Batas
Callback tiruan hanya menguji kontrak integrasi. Executable host produksi tetap harus menghubungkannya ke dialog konfirmasi sistem native yang menampilkan detail arsip dan memiliki tindakan batal sebagai pilihan aman.
