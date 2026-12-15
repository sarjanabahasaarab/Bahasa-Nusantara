# Fase 432 — Bootstrap jurnal keamanan persisten NAS

## Tujuan
Fase 431 menghubungkan operasi NAS dengan kontrak jurnal keamanan, tetapi executable host masih harus memasok objek penyimpan secara manual. Fase ini menambahkan jalur komposisi yang lebih langsung: executable tepercaya dapat memberikan `lokasiJurnalPeristiwaKeamanan`, lalu factory host membuat adapter penyimpanan Node persisten sendiri.

## Perubahan
- Menambahkan opsi `lokasiJurnalPeristiwaKeamanan` pada dependensi `buatHostPaketNAS`.
- Jalur harus absolut dan tidak boleh memiliki spasi di awal/akhir. Jalur relatif ditolak saat bootstrap.
- Bila penyimpan eksplisit tidak diberikan, factory membuat `buatPenyimpanPeristiwaKeamananNode` dari lokasi tetap tersebut.
- Penyimpan eksplisit tetap memiliki prioritas agar host yang sudah memiliki backend khusus tidak berubah perilakunya.
- Bila lokasi maupun penyimpan tidak diberikan, perilaku kompatibilitas lama tetap dipertahankan. Ini bukan klaim bahwa jurnal otomatis aktif pada semua executable.
- Operasi NAS tetap gagal-tertutup ketika penulisan jurnal keamanan gagal.

## Pengujian
`npm run test:nas-security-journal-bootstrap-v432` menguji:
1. Pratinjau dan pemasangan NAS tanpa injeksi objek penyimpan manual.
2. Pembacaan peristiwa dari instance penyimpan baru untuk membuktikan persistensi di disk.
3. Penolakan jalur relatif.
4. Penolakan operasi ketika integritas jurnal yang sudah ada rusak.

Backend POSIX hanya diuji pada Linux/macOS. Adapter ACL Windows belum disediakan oleh fase ini. Executable produksi tetap bertanggung jawab menentukan direktori privat yang dilindungi OS dan memasok jalur absolut tetap; renderer tidak boleh menentukan jalur tersebut.

## Batasan
Perubahan ini memperkuat komposisi factory NAS TypeScript. Ini belum membuktikan bahwa seluruh executable Linux C, Android WebView, atau layanan sistem lain sudah memakai factory tersebut. Domain DNS, firewall, driver, dan layanan sistem belum terhubung ke jurnal melalui fase ini.
