# Pratinjau GUI langsung dari Studio Perancang Visual

Studio Perancang Visual menyediakan tombol **Buka Pratinjau Native**. Pada server pengembangan lokal, tombol ini mengirim model proyek ke endpoint Vite `/__nusantara/visual-preview`. Plugin Vite memvalidasi proyek, membangun pohon widget melalui `buatHostPratinjauVisual`, lalu membuka halaman jendela hasil renderer GUI NUSANTARA pada tab baru.

## Menjalankan

1. Jalankan `npm install` jika dependensi belum dipasang.
2. Jalankan `npm run dev` pada komputer yang menjalankan proyek.
3. Buka Studio Perancang Visual.
4. Tambahkan atau ubah komponen, lalu tekan **Buka Pratinjau Native**.
5. Tab baru menampilkan hasil renderer GUI. Ubah desain dan tekan tombol tersebut lagi untuk membuat ulang pratinjau.

Endpoint hanya aktif pada Vite development server, hanya menerima permintaan POST dari origin localhost, dan membatasi ukuran proyek menjadi 1 MiB. Host GUI menggunakan alamat loopback dan dihentikan ketika server Vite ditutup atau pratinjau baru dibuat.

## Batasan saat ini

- Fitur ini adalah integrasi pratinjau renderer desktop berbasis WebView/HTTP, bukan executable desktop mandiri.
- Tombol tidak akan berfungsi pada build produksi statis atau preview jarak jauh yang tidak berjalan pada komputer lokal pengguna.
- Ini belum menjadi adaptor Android/iOS. Distribusi aplikasi native tetap memerlukan host platform dan pipeline build masing-masing.
- Tombol pada pohon widget tetap mengikuti event GUI framework; pengujian memastikan konten widget dirender melalui endpoint, bukan sekadar mock React.

## Pengujian

Jalankan `npm run test:visual-builder-preview`. Suite ini menyalakan Vite pada port acak, mengirim proyek contoh, membuka URL host, memeriksa konten HTML, dan memastikan permintaan lintas situs ditolak.
