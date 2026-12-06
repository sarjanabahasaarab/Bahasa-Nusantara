# Identitas Visual NUSANTARA OS

Identitas resmi proyek menggunakan lambang gerbang Nusantara berwarna emas, latar biru malam, aksen merah-putih, dan semboyan **Bersatu • Mandiri • Berdaulat**.

## Aset utama
- `assets/branding/nusantara-os-icon.jpg` — ikon resmi terpilih untuk desktop, aplikasi, dan paket OS.
- `assets/branding/nusantara-os-logo.svg` — lambang dan logotipe horizontal.
- `assets/branding/nusantara-os-boot.svg` — komposisi layar awal 16:9 sebagai acuan boot dan pemuatan.
- `assets/branding/nusantara-os-desktop.svg` — wallpaper desktop resmi.
- `assets/branding/nusantara-os-login.svg` — rancangan layar masuk resmi.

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
Aset identitas tersedia di repositori sebagai sumber resmi untuk antarmuka dan paket distribusi. Generator ISO menyertakan ikon, logo, komposisi splash, wallpaper desktop, dan rancangan layar masuk ke direktori `/boot/branding/`. GRUB memakai ikon JPG resmi sebagai gambar latar pada tahap bootloader, dengan fallback konsol/serial jika font atau mode grafis tidak tersedia. Ini **belum merupakan splash kernel**: setelah kernel mengambil alih, tampilan grafis masih memerlukan inisialisasi framebuffer dan renderer kernel. Progress pemuatan tidak ditampilkan sebagai persentase palsu.

Integrasi wallpaper dan layar masuk ke compositor serta autentikasi runtime masih harus dibuktikan melalui pengujian desktop nyata. Berkas SVG adalah aset desain, bukan bukti bahwa sesi desktop/login sudah berjalan.

## Lisensi
Mengikuti lisensi Apache-2.0 repositori.
