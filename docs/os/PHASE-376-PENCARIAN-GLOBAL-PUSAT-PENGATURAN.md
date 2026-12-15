# Fase 376 — Pencarian Global Pusat Pengaturan

## Perubahan
- Pencarian menelusuri nama kategori, nama modul, ringkasan, dan fitur di seluruh 15 kategori.
- Semua kata pada kueri harus cocok; pencarian tidak peka huruf besar/kecil dan memakai locale Indonesia.
- Hasil mempertahankan ID serta nama kategori asal agar antarmuka dapat berpindah ke kategori yang benar saat modul dipilih.
- Kueri kosong menghasilkan daftar kosong.

## Batasan
Pencarian hanya menemukan modul katalog. Status `bertahap` atau `direncanakan` tetap berlaku; hasil pencarian tidak mengaktifkan backend native atau mengubah konfigurasi perangkat.

## Validasi
`npx tsx pengujian/desktop/uji_pencarian_global_pengaturan_fase376.ts`
