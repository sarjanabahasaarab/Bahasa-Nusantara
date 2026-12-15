# Fase 509 — Pengamanan Transaksi Paket NAS

## Perubahan
- Pratinjau paket kini memerlukan pemeriksaan kesiapan host terbaru.
- Pemasangan dan penghapusan memeriksa ulang status keamanan tepat sebelum memanggil operasi host.
- Jika status host tidak tersedia, tidak valid, timeout, atau salah satu kontrol wajib gagal, operasi dihentikan di sisi UI.
- Pengujian menambahkan skenario host tidak aman dan memastikan metode operasi paket sama sekali tidak dipanggil.

## Batasan keamanan
Pemeriksaan UI merupakan lapisan pertahanan tambahan, bukan pengganti validasi native. Host tetap wajib memvalidasi token pratinjau, izin, tanda tangan, penerbit, dependensi, hak administrator, jurnal transaksi, dan kebijakan penghapusan secara atomik. Pemeriksaan status dan eksekusi memiliki potensi perubahan kondisi di antaranya; karena itu host native wajib mengulang pemeriksaan otorisasi di dalam transaksi.

## Pengujian
`npx tsx pengujian/desktop/uji_operasi_paket_nas_fase339.ts`, `npm run lint`, dan `npm run build`.
