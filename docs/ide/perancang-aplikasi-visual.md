# Perancang Aplikasi Visual NUSANTARA

Studio ini menyediakan alur awal pembuatan aplikasi dengan pendekatan visual.

## Fitur saat ini

- Menambahkan komponen Teks, Tombol, Kolom Masukan, Gambar, dan Kartu.
- Memilih komponen dari susunan layar dan mengubah judul, isi/petunjuk, serta lebar.
- Pratinjau responsif sederhana untuk ukuran ponsel dan desktop.
- Menghasilkan kerangka sumber .nusantara.
- Menyimpan dan memuat model proyek JSON versi 1.

## Cara menggunakan

1. Buka aplikasi NUSANTARA OS.
2. Pilih **Perancang Aplikasi Visual**.
3. Tambahkan komponen dari panel kiri.
4. Pilih komponen pada pratinjau atau susunan layar, lalu ubah propertinya.
5. Buka tab **Kode** untuk meninjau dan mengunduh sumber NUSANTARA.
6. Gunakan **Simpan Proyek** untuk menyimpan model JSON agar dapat dilanjutkan nanti.

## Batasan tahap ini

Pratinjau merupakan representasi visual di studio, bukan eksekusi widget GUI native. Kode yang dihasilkan adalah kerangka awal yang memuat representasi komponen; pengikatan peristiwa tombol, state formulir, tata letak native, aset gambar, dan integrasi langsung ke pipeline build aplikasi akan dikerjakan pada tahap lanjutan. Tombol pratinjau juga belum menjalankan aksi aplikasi.

Model JSON memiliki versi skema eksplisit (versi: 1) dan divalidasi saat dimuat. Jangan menganggap ekspor JSON sebagai paket aplikasi native.
