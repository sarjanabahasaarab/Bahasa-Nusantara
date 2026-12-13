# Fase 362 — Integrasi Cadangan Kunci di Pengaturan

- Menambahkan tindakan cadangkan dan pulihkan pada panel Pengelola Kunci Audit NAS.
- Kata sandi hanya dikirim melalui panggilan native yang berizin admin; input dikosongkan setelah operasi.
- Dialog simpan/buka disediakan executable host. Renderer tidak menentukan atau menerima jalur filesystem.
- Host membatasi bundle ke 16 KiB, memakai fungsi enkripsi scrypt + AES-256-GCM dari Fase 361, dan pemulihan tetap nonaktif.
- Pemulihan gagal-aman pada kata sandi salah, bundle rusak, ID duplikat, atau binding native tidak tersedia.
- Uji UI memakai mock; integrasi dialog native nyata masih harus disediakan dan disertifikasi oleh executable host.
