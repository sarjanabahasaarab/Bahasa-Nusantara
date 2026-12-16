# Fase 431 — Integrasi Operasi NAS ke Jurnal Keamanan Terpadu

## Perubahan
- Komposisi host NAS menerima `penyimpanPeristiwaKeamanan` dari proses host tepercaya.
- Setiap audit operasi NAS yang sudah tercatat pada audit NAS lama juga diteruskan ke kontrak Fase 429:
  - `pratinjau` menjadi `pratinjau_paket`
  - `pasang` menjadi `pasang_paket`
  - `hapus` menjadi `hapus_paket`
- Domain dan sumber ditetapkan host (`paket_nas`, `host_paket_nas)); hasil, waktu, ID aplikasi dan ringkasan diambil dari audit operasi yang sebenarnya.
- Audit NAS lama tetap berjalan. Jika penyimpan jurnal keamanan terpadu dikonfigurasi tetapi gagal menulis, operasi NAS gagal tertutup dan tidak dilaporkan berhasil.
- Dependensi penyimpan harus dibuat dan disuntikkan oleh executable host; renderer tidak dapat memasok lokasi jurnal atau implementasi penyimpanan.

## Pengujian
- Integrasi dengan penyimpan persisten Fase 430 pada Linux/macOS: pratinjau dan pemasangan menghasilkan rekaman yang dapat dibaca kembali.
- Verifikasi domain, sumber, aksi, hasil, dan integritas jurnal.
- Simulasikan kegagalan penulisan jurnal terpadu dan pastikan pratinjau tidak dinyatakan berhasil.

## Batasan
- Integrasi ini mencakup jalur layanan host NAS yang menggunakan `buatHostPaketNAS`; tidak otomatis mengaudit instalasi Android bridge yang terpisah atau setiap proses OS.
- Host executable produksi harus menginjeksi penyimpan persisten yang jalurnya ditetapkan konfigurasi host. Tanpa injeksi tersebut, perilaku audit NAS lama tetap berlaku dan jurnal lintas-domain tidak aktif.
- Belum ada integrasi sumber DNS, firewall, driver, atau layanan sistem.
