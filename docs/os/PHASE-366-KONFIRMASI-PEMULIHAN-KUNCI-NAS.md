# Fase 366 — Konfirmasi Aman Pemulihan Kunci NAS

## Perubahan
- Pemulihan mendekripsi dan mengautentikasi bundle terlebih dahulu dengan AES-256-GCM.
- Sebelum penyimpanan, proses host meminta konfirmasi native yang menampilkan ID kunci hasil pemulihan.
- Jika pengguna membatalkan, tidak ada kunci yang ditulis atau diaktifkan.
- Host menolak pemulihan jika dialog konfirmasi native belum dikonfigurasi.
- Penyimpanan tetap create-only; ID yang sudah ada tidak pernah ditimpa.
- Kunci aktif tidak disentuh. Kunci pulihan baru tetap nonaktif dan aktivasi tetap tindakan terpisah yang memerlukan otorisasi administrator.

## Kontrak executable host
Executable host harus mengisi konfirmasiPemulihanKunciNative dengan dialog sistem tepercaya. Dialog harus menampilkan ID kunci yang diberikan host dan mengembalikan true hanya setelah administrator menyetujui. Jangan mengganti kontrak ini dengan konfirmasi renderer atau nilai yang dikirim renderer.

## Pengujian
- Penolakan konfirmasi tidak mengubah penyimpanan maupun kunci aktif.
- Persetujuan memulihkan kunci sebagai nonaktif dan mempertahankan kunci aktif lama.
- ID duplikat tidak tertimpa.
- Kata sandi salah tidak memicu dialog konfirmasi dan tidak menyimpan kunci.