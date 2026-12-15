# Fase 430 — Penyimpanan Persisten Peristiwa Keamanan

## Implementasi
- Menambahkan penyimpan host Node POSIX yang menghubungkan kontrak Fase 429 ke adapter filesystem audit native yang sudah ada.
- Jurnal JSON Lines menyimpan peristiwa tervalidasi dengan rantai SHA-256 (hash rekaman sebelumnya dan hash rekaman saat ini), validasi skema saat pembacaan, serta penolakan tulis jika jurnal rusak.
- Penyimpanan memakai pemeriksaan pemilik proses, direktori privat 0700, berkas privat 0600, penolakan symlink, pembukaan tanpa mengikuti symlink bila didukung, dan fsync dari adapter host.
- Penulisan diserialisasi dalam satu proses host, batas jurnal 4 MiB, pembacaan maksimal 500 peristiwa, serta verifikasi dan pembacaan setelah proses dibuat ulang.
- Backend diekspos sebagai kontrak PenyimpanPeristiwaKeamanan agar dapat disuntikkan ke pencatat Fase 429 oleh proses host.

## Batasan keamanan dan integrasi
- Adapter ini hanya mendukung Linux/macOS. Platform lain gagal tertutup sampai adapter ACL native yang sesuai tersedia.
- Satu proses host harus menjadi satu-satunya penulis jurnal; antrean ini tidak menyediakan penguncian lintas proses.
- Hash-chain mendeteksi perubahan/corruption pada jurnal yang ada, tetapi bukan tanda tangan anti-pemalsuan jika administrator/root dapat mengganti seluruh jurnal dan menghitung ulang hash.
- Fase ini menyediakan backend persistensi, bukan klaim bahwa semua domain sudah menghasilkan peristiwa. Integrasi DNS, firewall, driver, layanan sistem, dan wiring executable host tetap harus dilakukan terpisah.
- Batas 4 MiB menghentikan penulisan secara fail-closed; rotasi/retensi jurnal lintas-domain belum diaktifkan.
