# Identitas Visual NUSANTARA OS

Identitas resmi proyek menggunakan lambang gerbang Nusantara berwarna emas, latar biru malam, aksen merah-putih, dan semboyan **Bersatu • Mandiri • Berdaulat**.

## Aset utama
- `assets/branding/nusantara-os-icon.jpg` — ikon resmi terpilih untuk desktop, aplikasi, dan paket OS.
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
- Ikon JPG ini adalah gambar identitas utama yang disetujui. Buat varian PNG/ICO beresolusi lebih tinggi dari master artwork saat packaging; jangan mengganti desain tanpa persetujuan.

## Status integrasi sistem
Aset identitas tersedia di repositori sebagai sumber resmi untuk antarmuka dan paket distribusi. Generator ISO Phase 50 menyertakan ikon, logo, dan komposisi splash ke dalam direktori `/boot/branding/` pada ISO. Ini memastikan aset ikut didistribusikan, tetapi **belum berarti splash ditampilkan saat boot**: GRUB/kernel belum merender SVG/JPEG tersebut. Tampilan saat boot perangkat keras tetap memerlukan renderer framebuffer/boot UI. Progress pemuatan harus terhubung ke status boot nyata, bukan animasi atau persentase palsu.

## Lisensi
Mengikuti lisensi Apache-2.0 repositori.
