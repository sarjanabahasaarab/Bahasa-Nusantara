# Fase 397 — Integrasi inventaris aplikasi ke Pengaturan

## Perubahan
- Memperbarui pemeriksaan kontrak host WebKitGTK agar sesuai dengan bridge aktual yang kini mengekspos `aplikasi` dan `pengaturan`.
- Menambahkan pemeriksaan bahwa menu **Pengaturan → Manajemen Aplikasi** benar-benar merender halaman inventaris.
- Memastikan halaman membaca inventaris melalui layanan native, menyediakan muat ulang dan pencarian, serta hanya menandai inventaris tersedia setelah respons host tervalidasi.
- Menambahkan pemeriksaan batas 2.000 entri dan penolakan ID aplikasi duplikat.

## Temuan CI yang diperbaiki
Workflow lama masih mengharapkan objek bridge `{versiApi:1,pengaturan}`. Sejak Fase 396, kontrak yang benar adalah `{versiApi:1,aplikasi,pengaturan}`. Ketidaksinkronan pemeriksaan statis inilah yang menyebabkan regresi pada pengujian host Linux dan rangkaian `npm test`.

## Batasan
Inventaris Linux tetap membaca paket dpkg saja (Debian/Ubuntu). Fase ini tidak mengaktifkan pemasangan atau penghapusan paket. Operasi NAS tetap tunduk pada verifikasi, otorisasi, dan audit backend native.

## Validasi
Pengujian kontrak host diperluas untuk memeriksa sambungan UI dan layanan inventaris. CI GitHub harus lulus sebelum perubahan dinyatakan tervalidasi.
