# Phase 603 — Gerbang kemandirian sistem dan Bahasa Indonesia

## Keputusan
NUSANTARA OS adalah sistem operasi mandiri dengan kernel, ABI, HAL/driver, layanan, desktop, paket aplikasi, dan bahasa pengembangan sendiri. Kompatibilitas aplikasi lain disediakan sebagai subsistem terpisah. Bahasa Indonesia menjadi bahasa utama antarmuka dan alur pengembangan resmi.

## Batas penting
Kode adapter yang memakai utilitas host seperti nmcli, wpctl, brightnessctl atau API desktop Linux hanya untuk bring-up/pengujian pada mesin pengembangan. Kode tersebut bukan layanan target dan tidak boleh menjadi dependensi runtime image NUSANTARA OS mandiri.

Fitur perangkat keras harus memiliki kontrak NUSANTARA yang tidak bergantung pada nama perintah host, kemudian diimplementasikan melalui HAL/driver dan layanan target. Toolchain host boleh digunakan untuk membangun image, tetapi hasil harus boot mandiri tanpa kernel OS induk.

## Kompatibilitas
Aplikasi Linux, Windows, Android, dan macOS tidak dijanjikan berjalan otomatis. Masing-masing membutuhkan loader, ABI/API, pustaka, runtime/layanan, model keamanan, tinjauan lisensi, dan matriks aplikasi uji. Prioritas pertama adalah aplikasi asli NUSANTARA.

## Bahasa
Menu, bantuan, pesan, dokumentasi, terminal, perintah administrasi, dan alat pengembang resmi menggunakan Bahasa Indonesia. Nama standar, format biner, instruksi CPU, simbol ABI, dan API eksternal tetap mengikuti spesifikasinya dengan penjelasan Bahasa Indonesia.

## Dampak implementasi
Audit fitur desktop berikutnya wajib memisahkan:
1. adapter pengembangan host;
2. kontrak layanan NUSANTARA;
3. implementasi target melalui kernel/HAL/driver;
4. lapisan kompatibilitas aplikasi asing.

Tidak boleh mengklaim fitur terintegrasi ke target hanya karena berhasil pada desktop host.
