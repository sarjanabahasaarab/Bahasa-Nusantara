# Perbaikan Identitas Visual ISO — Phase 214

## Masalah
Aset identitas resmi sudah ada, tetapi `scripts/make-iso` sebelumnya hanya menyalin kernel dan membuat GRUB konfigurasi serial-only. Akibatnya aset tidak pernah dimasukkan ke ISO dan splash GRUB tidak mungkin tampil.

## Perbaikan
- Salin ikon resmi JPG, logo SVG, dan referensi splash SVG ke `/boot/branding/` pada ISO.
- Sertakan font GRUB Unicode agar `gfxterm` dapat diaktifkan secara konsisten.
- Aktifkan modul video, gfxterm, dan JPEG; tampilkan ikon resmi sebagai latar GRUB.
- Pertahankan serial dan konsol sebagai jalur fallback.
- Gagal dengan pesan yang jelas jika aset wajib atau font GRUB tidak tersedia, alih-alih menghasilkan ISO tanpa identitas.

## Validasi
Workflow Phase 214 menjalankan pemeriksaan sintaks shell dan simulasi `grub-mkrescue` untuk memastikan semua aset, font, dan konfigurasi benar-benar berada dalam staging ISO.

## Batasan
Splash ini adalah tampilan bootloader GRUB. Splash setelah kernel mengambil alih tetap memerlukan renderer framebuffer kernel; perubahan ini tidak mengklaim bahwa tampilan kernel grafis sudah aktif.
