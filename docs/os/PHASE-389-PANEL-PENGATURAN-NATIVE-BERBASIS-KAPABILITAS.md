# Fase 389 — Panel Pengaturan Native Berbasis Kapabilitas

## Tujuan
Menghubungkan modul Pengaturan yang sudah memiliki kontrak host ke kontrol antarmuka yang hanya aktif jika backend native benar-benar mengumumkan kapabilitasnya.

## Perubahan
- Menambahkan `PanelPengaturanNative` untuk modul Koneksi, Keamanan Sesi, Profil Pengguna, Preferensi Suara, dan Skala Layar.
- Panel menggunakan `AdapterPengaturanNative` dan `LayananPengaturanDesktop`; tidak menyimpan nilai tiruan di browser.
- Kontrol dinonaktifkan bila host tidak menyediakan kapabilitas atau nilai awal tidak berhasil dibaca.
- Setiap perubahan dikirim melalui Host API v1 dan status sukses hanya ditampilkan setelah backend mengonfirmasi.
- Nilai volume, skala tampilan, dan nama pengguna tetap melewati validasi layanan yang sudah ada.
- Menambahkan uji integrasi alur backend → Host API v1 RPC → adapter renderer → layanan Pengaturan.
- Menambahkan perintah uji Fase 389 ke rangkaian regresi utama.

## Batasan yang tetap berlaku
- Panel ini tidak memasang driver, mengubah konfigurasi jaringan, atau mengaktifkan layanan sistem dengan sendirinya.
- Tanpa backend native yang dipasang executable tepercaya, seluruh kontrol terkait tetap terkunci.
- Implementasi executable desktop/WebView yang memasang Host API dan backend platform masih merupakan pekerjaan terpisah. Fase ini tidak mengklaim aplikasi desktop native sudah selesai.
- Pengujian dengan backend tiruan hanya membuktikan kontrak dan alur RPC; bukan bukti perangkat keras benar-benar berubah.
