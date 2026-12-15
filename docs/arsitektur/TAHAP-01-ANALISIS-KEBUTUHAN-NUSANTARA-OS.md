# Tahap 1 — Perencanaan dan Analisis Kebutuhan NUSANTARA OS

**Status:** Selesai sebagai dokumen fondasi  
**Tanggal:** 14 Desember 2026  
**Cakupan:** Komputer x86_64 dan perangkat Android  
**Bahasa utama:** Bahasa Indonesia

## 1. Tujuan
Menetapkan visi, kebutuhan, batas cakupan, risiko, dan kriteria penerimaan sebelum desain arsitektur serta implementasi dilanjutkan. Dokumen ini menjadi acuan bersama bagi kernel, layanan sistem, desktop, pengelola berkas, pengaturan, aplikasi, dan dukungan perangkat.

## 2. Visi
NUSANTARA OS dikembangkan sebagai sistem operasi mandiri dengan identitas, pengalaman pengguna, layanan sistem, format aplikasi, dan perangkat pengembangan dalam ekosistem NUSANTARA. Bahasa Indonesia menjadi bahasa utama antarmuka dan dokumentasi pengguna. Standar teknis luar tetap dapat digunakan untuk interoperabilitas, tanpa mengklaim dukungan yang belum diuji.

Kemandirian berarti kode inti, antarmuka, kebijakan, layanan, dan pengalaman pengguna dikendalikan proyek NUSANTARA. Dukungan perangkat keras tetap membutuhkan spesifikasi dan driver. Kompatibilitas aplikasi lintas platform membutuhkan adaptor, runtime, lapisan kompatibilitas, atau porting; mengganti ekstensi berkas saja tidak cukup.

## 3. Sasaran perangkat
- Komputer x86_64 sebagai sasaran awal kernel dan desktop.
- Android sebagai sasaran pengalaman NUSANTARA Mobile dan layanan pendamping; kemampuan native wajib dibuktikan melalui build serta uji perangkat.
- ARM64 dan perangkat lain menjadi perluasan setelah jalur awal stabil.

## 4. Kebutuhan fungsional
| ID | Area | Kebutuhan minimum |
|---|---|---|
| F-01 | Boot | Proses awal, pemilihan perangkat boot, pemeriksaan integritas, pesan kegagalan. |
| F-02 | Kernel | CPU, memori, interupsi, proses/thread, isolasi hak akses. |
| F-03 | Driver | Antarmuka driver dan deteksi perangkat; pengujian per perangkat. |
| F-04 | Sistem berkas | Baca/tulis, direktori, izin, metadata, pencarian, pemulihan kegagalan. |
| F-05 | Desktop | Layar masuk, desktop, panel, menu aplikasi, notifikasi, jendela, pintasan. |
| F-06 | Pengelola berkas | Jelajah folder, operasi berkas, pencarian, pratinjau, informasi berkas. |
| F-07 | Pengaturan | Pusat pengaturan untuk informasi OS/perangkat, tampilan, jaringan, suara, akun, keamanan, penyimpanan, pembaruan, dan aplikasi. |
| F-08 | Aplikasi | Pemasangan, pembaruan, penghapusan, izin, sumber, dan status melalui alur terpadu. |
| F-09 | Format aplikasi | Format asli .NAS dengan manifes, penerbit, versi, dependensi, izin, dan tanda tangan paket. |
| F-10 | Terminal | Perintah Bahasa Indonesia sebagai pengalaman utama dengan jalur interoperabilitas teknis. |
| F-11 | Perkakas pengembang | Bahasa dan alat NUSANTARA untuk membangun aplikasi serta layanan sistem. |
| F-12 | Jaringan | Pengelolaan koneksi, diagnostik, dan perlindungan kredensial. |
| F-13 | Pembaruan | Paket bertanda tangan, verifikasi integritas, pencatatan, pemulihan/rollback. |
| F-14 | Aksesibilitas | Skala teks, kontras, navigasi papan ketik, pembaca layar. |
| F-15 | Mobile | Navigasi sentuh, layar adaptif, siklus hidup aplikasi, integrasi perangkat yang diizinkan. |

## 5. Kebutuhan nonfungsional
- Keamanan: hak minimum, isolasi proses, validasi masukan, tanda tangan paket, perlindungan data.
- Keandalan: kegagalan aplikasi tidak menjatuhkan seluruh sistem; penyimpanan penting konsisten.
- Kinerja: boot, respons desktop, memori, dan daya diukur dengan metode serta perangkat yang dicatat.
- Kemudahan: istilah dan pesan menggunakan Bahasa Indonesia yang konsisten.
- Pemeliharaan: modul, antarmuka terdokumentasi, pengujian otomatis, dan kebijakan versi.
- Privasi: telemetri non-esensial transparan, dapat dikendalikan, dan memerlukan persetujuan.
- Kompatibilitas: setiap klaim dukungan harus disertai matriks pengujian dan batasan.

## 6. Prinsip kompatibilitas
1. Manajemen Aplikasi menampilkan asal: NUSANTARA, Linux, Windows, macOS, atau Android.
2. Pengalaman pemasangan dibuat konsisten, sedangkan backend dipisah menurut format dan platform.
3. .NAS adalah format asli NUSANTARA; ekstensi tidak otomatis membuat aplikasi platform lain dapat dijalankan.
4. Dukungan format luar hanya dinyatakan tersedia jika parser, keamanan, runtime/lapisan kompatibilitas, dan pengujian nyata tersedia.
5. Aplikasi yang membutuhkan layanan atau perangkat keras khusus mungkin memerlukan porting atau versi native.

## 7. Batas tahap awal
Prioritas awal adalah fondasi komputer x86_64: boot yang dapat diverifikasi, kernel minimal, memori dan proses terisolasi, sistem berkas dasar, lalu lingkungan desktop yang dapat dijalankan. Mobile dan kompatibilitas aplikasi luas dikembangkan bertahap setelah antarmuka inti stabil.

Di luar cakupan tahap awal: menjamin semua aplikasi komersial lintas platform berjalan tanpa perubahan; mendukung semua perangkat keras tanpa driver; menggantikan firmware; atau menyatakan siap produksi sebelum uji perangkat nyata, keamanan, pemulihan, dan pembaruan selesai.

## 8. Risiko dan mitigasi
| Risiko | Mitigasi |
|---|---|
| Cakupan terlalu luas | Prioritaskan x86_64 dan tetapkan gerbang tahap. |
| Driver tidak tersedia | Susun daftar perangkat sasaran dan matriks driver. |
| Klaim kompatibilitas berlebihan | Tandai status direncanakan, eksperimental, atau teruji. |
| Gagal boot/pembaruan | Uji VM dan perangkat nyata; siapkan log serta rollback. |
| Istilah tidak konsisten | Tetapkan glosarium Bahasa Indonesia. |
| Paket berbahaya | Validasi manifes, tanda tangan, sumber, izin, dependensi. |

## 9. Kriteria penerimaan Tahap 1
- [x] Visi dan sasaran perangkat ditetapkan.
- [x] Kebutuhan fungsional inti didaftarkan dengan ID.
- [x] Kebutuhan nonfungsional ditetapkan.
- [x] Prinsip kompatibilitas dan batas klaim dukungan dijelaskan.
- [x] Risiko dan mitigasi dicatat.
- [x] Batas cakupan awal dan gerbang tahap berikutnya ditentukan.

## 10. Gerbang Tahap 2
Tahap berikutnya adalah perancangan arsitektur sistem: pemisahan kernel, layanan sistem, driver, sistem berkas, antarmuka grafis, manajer aplikasi, keamanan, dan jalur boot; termasuk diagram dependensi serta kontrak antarmodul.

## 11. Catatan status
Dokumen ini menyelesaikan pekerjaan perencanaan dan analisis kebutuhan. Ini bukan bukti bahwa seluruh fitur telah diimplementasikan atau berjalan pada perangkat fisik. Implementasi dan pengujian akan dilacak pada tahap berikutnya.
