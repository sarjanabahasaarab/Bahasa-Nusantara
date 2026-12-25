# Phase 601 — Kejelasan status Terminal desktop

## Temuan
Workflow desktop-shell gagal pada kontrak sumber Phase 590 karena UI terminal tidak lagi menyatakan bahwa eksekusi perintah native belum tersedia. Kode terminal saat ini hanya memproses tiga perintah demonstrasi di state UI dan tidak meneruskan perintah ke host sistem.

## Perbaikan
- Tambahkan pemberitahuan yang terlihat di jendela Terminal bahwa eksekusi perintah native belum tersedia.
- Tegaskan bahwa input yang diterima hanya pratinjau perintah bantuan.
- Tidak menambahkan jalur eksekusi shell atau perintah sistem yang belum memiliki model izin dan sandbox.

## Validasi
Jalankan ulang desktop-shell dan seluruh tes terkait. Build/lint sebelumnya pada PR #1326 lulus; kegagalan yang dianalisis berada pada tes kontrak desktop-shell.
