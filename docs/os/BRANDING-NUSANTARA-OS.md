# Identitas Visual NUSANTARA OS

Identitas resmi proyek menggunakan lambang gerbang Nusantara berwarna emas, latar biru malam, aksen merah-putih, dan semboyan **Bersatu • Mandiri • Berdaulat**.

## Aset utama
- `assets/branding/nusantara-os-mark.svg` — lambang persegi untuk ikon dan avatar.
- `assets/branding/nusantara-os-logo.svg` — lambang dan logotipe horizontal.
- `assets/branding/nusantara-os-boot.svg` — komposisi layar awal 16:9 sebagai acuan boot dan pemuatan.

## Palet warna
| Peran | Warna |
|---|---|
| Latar utama | `#10182D` |
| Emas identitas | `#D6A84F` |
| Merah aksen | `#C52B3B` |
| Putih | `#F8FAFC` |
| Teks sekunder | `#DBE4F2` |

## Aturan pemakaian
- Gunakan lambang persegi pada ikon; hindari teks kecil pada ukuran ikon.
- Gunakan logo horizontal pada README, situs, dokumentasi, dan halaman pengenalan.
- Pertahankan proporsi dan ruang kosong di sekeliling lambang.
- SVG adalah sumber vektor utama; PNG/ICO untuk paket distribusi dibuat pada tahap packaging.

## Status integrasi sistem
Aset identitas tersedia di repositori sebagai sumber resmi untuk antarmuka dan paket distribusi. Splash adalah komposisi visual statis; **belum dipasang ke jalur boot kernel**. Menampilkannya saat boot perangkat keras memerlukan renderer framebuffer/boot UI dan integrasi aset gambar pada pipeline ISO. Progress pemuatan harus terhubung ke status boot nyata, bukan animasi atau persentase palsu.

## Lisensi
Mengikuti lisensi Apache-2.0 repositori.
