# Integrasi Identitas Desktop NUSANTARA OS

## Tujuan
Logo master NUSANTARA OS menjadi identitas visual yang konsisten sejak komputer dinyalakan, saat layar masuk, hingga desktop siap dipakai.

## Aset visual
- `assets/branding/nusantara-os-icon.jpg`: ikon master yang disetujui.
- `assets/branding/nusantara-os-boot.svg`: rancangan layar boot 16:9.
- `assets/branding/nusantara-os-desktop.svg`: rancangan wallpaper desktop.
- `assets/branding/nusantara-os-login.svg`: rancangan layar masuk.
- `assets/branding/nusantara-os-mark.svg`: lambang vektor bersama.

## Urutan tampilan yang dituju
1. Firmware/bootloader menampilkan identitas NUSANTARA OS. GRUB saat ini menggunakan ikon JPG sebagai latar grafis dan mempertahankan fallback konsol/serial.
2. Setelah kernel mengambil alih, renderer framebuffer menampilkan lambang NUSANTARA OS. Renderer memerlukan framebuffer yang sudah dipetakan; jangan menganggap splash GRUB otomatis berlanjut ke kernel.
3. Layar masuk menggunakan komposisi `nusantara-os-login.svg`.
4. Setelah autentikasi berhasil, desktop menggunakan `nusantara-os-desktop.svg` sebagai wallpaper dan lambang yang sama pada menu utama/dock.
5. Status pemuatan hanya boleh menampilkan tahap yang benar-benar dilaporkan sistem; jangan membuat persentase kemajuan palsu.

## Kontrak implementasi desktop
- Gunakan palet identitas: navy `#10182D`, emas `#D6A84F`, merah `#C52B3B`, putih `#F8FAFC`.
- Satu sumber lambang: `nusantara-os-mark.svg`; jangan menggambar ulang logo dengan bentuk berbeda.
- Sediakan fallback teks/konsol bila backend grafis tidak tersedia.
- Login harus terhubung ke autentikasi OS sungguhan sebelum menjadi layar masuk produksi; rancangan SVG bukan autentikasi.
- Wallpaper dan login SVG adalah aset desain yang siap diintegrasikan oleh compositor/shell; keberadaan berkas saja tidak membuktikan keduanya sudah tampil pada perangkat.

## Kriteria penerimaan
- Bootloader menampilkan ikon resmi pada mode grafis dan tetap dapat boot lewat serial/konsol.
- Splash kernel menampilkan lambang master atau representasi vektor yang identik, setelah framebuffer tersedia.
- Login dan desktop memakai aset resmi serta skala yang sesuai resolusi.
- Uji QEMU dan uji perangkat fisik membuktikan urutan boot sampai desktop; uji struktural tidak dianggap bukti boot nyata.

## Status
Aset wallpaper dan layar masuk telah ditambahkan. Integrasi runtime login/compositor dan verifikasi boot penuh tetap menjadi pekerjaan implementasi berikutnya.
