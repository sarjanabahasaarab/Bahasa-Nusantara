# Fase 289 — Grid Dinamis Pengelola Berkas

## Tujuan
Mengganti asumsi enam tile demo dengan perhitungan grid yang mengikuti jumlah item dan ukuran area konten jendela.

## Fitur
- Kolom dihitung otomatis dari lebar area konten.
- Baris terlihat dihitung dari tinggi area konten.
- Mendukung 128 item (batas controller yang sudah ada), dengan offset awal per baris untuk navigasi/scroll.
- Posisi tile dihitung dari indeks item, sehingga daftar dapat berubah tanpa posisi hard-coded.
- Hit-test mengembalikan indeks item sebenarnya, termasuk saat offset scroll tidak nol.
- Area klik memakai batas kanan/bawah eksklusif.

## Validasi
Workflow C11 ketat memakai -Wall -Wextra -Werror -pedantic, AddressSanitizer, dan UndefinedBehaviorSanitizer. Tes mencakup viewport 640x480, 1000x700, 128 item, offset scroll, hit-test, offset tidak sejajar baris, direktori kosong, dan viewport terlalu kecil.

## Batasan
Modul ini menyediakan model layout dan hit-test dinamis. Penggabungan langsung ke renderer scene utama dan adapter input desktop menjadi langkah berikutnya. Data yang ditampilkan tetap bersumber dari controller/VFS RAM, bukan filesystem persisten pada disk.
