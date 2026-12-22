# Arsitektur Kemandirian NUSANTARA OS

Status: keputusan arsitektur proyek  
Berlaku untuk: kernel, layanan sistem, desktop, aplikasi, installer, dan distribusi ISO

## Tujuan

NUSANTARA OS adalah sistem operasi baru yang berdiri sendiri. Linux, Windows, macOS, dan Android bukan basis sistem, bukan runtime wajib, dan bukan sumber kebenaran bagi konfigurasi inti NUSANTARA OS.

Kompatibilitas dengan software platform lain merupakan kemampuan tambahan yang berjalan di atas fondasi NUSANTARA OS. Kompatibilitas tidak boleh mengubah identitas atau menjadikan OS lain sebagai dependensi boot dan operasi inti.

## Prinsip yang wajib dipenuhi

1. **Boot mandiri.** Bootloader, kernel, init, dan layanan dasar NUSANTARA harus dapat dimulai tanpa memasang atau menjalankan OS lain.
2. **Layanan native.** Pengaturan jaringan, perangkat, akun, penyimpanan, keamanan, daya, proses, pembaruan, dan aplikasi harus berbicara dengan layanan sistem NUSANTARA melalui kontrak API/IPC milik NUSANTARA.
3. **UI tidak mengetahui backend host.** Komponen desktop dan Pusat Pengaturan hanya menggunakan kontrak layanan NUSANTARA. UI tidak menjalankan perintah shell Linux/Windows/macOS/Android.
4. **Adapter host bukan fondasi produk.** Adapter Linux yang saat ini dipakai untuk bring-up, pengujian, atau pengembangan harus dipisahkan, diberi label eksplisit, dan dapat ditiadakan dari image rilis native.
5. **Tidak ada klaim palsu.** Modul yang masih memakai adapter host, mock, atau data inventaris terbatas harus menampilkan status yang jujur. Keberhasilan permintaan harus diverifikasi melalui read-back dari layanan yang berwenang.
6. **Keamanan berdasarkan otoritas native.** Hak administrator, autentikasi, izin aplikasi, isolasi proses, tanda tangan paket, dan kebijakan keamanan ditegakkan oleh layanan/kernel NUSANTARA, bukan hanya oleh dialog UI.
7. **Format dan ekosistem sendiri.** Paket native, repositori, pembaruan, SDK, dokumentasi, serta bahasa pemrograman INDONESIA dikembangkan sebagai bagian ekosistem NUSANTARA.

## Lapisan arsitektur target

```text
Aplikasi NUSANTARA dan aplikasi kompatibilitas
                    |
Desktop / Pusat Pengaturan NUSANTARA
                    |
API layanan sistem NUSANTARA (versi dan kapabilitas)
                    |
IPC / RPC native dengan autentikasi dan otorisasi
                    |
Layanan sistem NUSANTARA
  | jaringan | perangkat | akun | keamanan | paket |
                    |
Kernel, driver, memori, proses, penyimpanan NUSANTARA
                    |
Perangkat keras dan standar terbuka
```

## Kebijakan kompatibilitas software

- **Native NUSANTARA:** format paket, API, runtime, dan SDK resmi; menjadi jalur utama.
- **Windows:** lapisan kompatibilitas API/ABI dan format executable yang dikembangkan serta diuji terpisah.
- **Linux:** kompatibilitas ABI/user-space untuk aplikasi yang dipilih; bukan penggunaan distribusi Linux sebagai basis OS.
- **macOS:** hanya melalui pendekatan kompatibilitas yang sah dan layak secara teknis; aplikasi yang membutuhkan komponen proprietary Apple atau perangkat keras/layanan Apple tertentu mungkin tidak dapat dijalankan.
- **Android:** runtime dan API aplikasi Android yang berjalan sebagai aplikasi di NUSANTARA; targetnya bukan menjadikan Android sebagai OS induk. Kebutuhan layanan Google, Play Integrity, ARM, dan lisensi aplikasi harus dinilai per aplikasi.

Tidak ada janji bahwa seluruh aplikasi dari platform lain akan berjalan. Setiap keluarga aplikasi memerlukan matriks kompatibilitas, pengujian, dan dokumentasi batasan.

## Tahapan penerapan

### Tahap A — audit dan pemisahan dependensi
- Inventaris seluruh pemanggilan perintah host, library host, syscall, dan asumsi filesystem.
- Klasifikasikan setiap modul: native NUSANTARA, adapter pengembangan, mock/test, atau belum tersedia.
- Tandai fitur Settings yang belum dilayani backend native sebagai bertahap/tidak tersedia.

### Tahap B — kontrak layanan native
- Definisikan kontrak bertipe dan berversi untuk jaringan, perangkat, keamanan, akun, penyimpanan, aplikasi, daya, dan pembaruan.
- Sertakan capability discovery, error terstruktur, permission scope, request ID, dan read-back.
- Uji kontrak dengan provider palsu dan provider kernel/layanan native.

### Tahap C — implementasi kernel dan layanan
- Implementasikan IPC, identitas proses, otorisasi, driver model, serta layanan native.
- Ganti adapter host satu per satu; jangan mengeklaim layanan native sebelum ada implementasi dan pengujian nyata.

### Tahap D — distribusi mandiri
- Buat profil build native yang tidak memasukkan adapter Linux.
- Uji boot, login, Pengaturan, jaringan, penyimpanan, instalasi aplikasi, pembaruan, dan pemulihan di QEMU serta perangkat fisik.
- Terbitkan ISO hanya setelah artefak, checksum, log boot, dan hasil pengujian dapat direproduksi.

### Tahap E — kompatibilitas lintas platform
- Bangun setiap runtime/lapisan kompatibilitas sebagai komponen terisolasi dan opsional.
- Terapkan sandbox, izin, pembatasan filesystem/jaringan, dan verifikasi sumber aplikasi.
- Publikasikan daftar aplikasi yang lulus, parsial, atau tidak kompatibel.

## Kriteria penerimaan kemandirian

Rilis tidak boleh disebut mandiri hanya karena UI memakai merek NUSANTARA. Setidaknya harus dibuktikan bahwa:

- ISO boot pada mesin target tanpa OS host terpasang.
- Kernel dan layanan inti berasal dari build NUSANTARA.
- Pusat Pengaturan menggunakan API layanan native, bukan perintah host.
- Operasi perangkat dan jaringan yang diklaim tersedia benar-benar bekerja serta diverifikasi.
- Instalasi dan pembaruan paket native berjalan dengan verifikasi tanda tangan/integritas.
- Build rilis dapat dibuat tanpa adapter host yang dilarang.
- Pengujian boot, keamanan, pemulihan, dan perangkat keras mempunyai bukti CI serta pengujian fisik.

## Kondisi awal yang diketahui

Pada basis kode saat keputusan ini dibuat, kontrak host desktop masih memuat jembatan pengaturan dan jaringan; katalog Pengaturan sendiri menyatakan banyak modul masih bertahap atau direncanakan. Integrasi host Linux juga telah memiliki pengujian. Karena itu pekerjaan berikutnya adalah memisahkan adapter Linux dari kontrak layanan NUSANTARA, bukan memperluas ketergantungan Linux sebagai solusi permanen.

Dokumen ini menetapkan arah arsitektur. Dokumen ini **bukan** pernyataan bahwa seluruh layanan native, kompatibilitas empat platform, atau ISO siap pakai sudah selesai.
