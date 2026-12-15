# Tahap 2 — Perancangan Arsitektur Sistem NUSANTARA OS

**Status:** Selesai sebagai rancangan arsitektur  
**Tanggal:** 14 Desember 2026  
**Dasar:** Tahap 1 — Perencanaan dan Analisis Kebutuhan  
**Target pertama:** PC x86_64 melalui QEMU, kemudian perangkat fisik yang tercantum dalam matriks dukungan.

> Dokumen ini menetapkan batas komponen dan kontrak rancangan. Ini bukan bukti bahwa seluruh komponen sudah diimplementasikan atau berhasil di-boot.

## 1. Tujuan arsitektur

Arsitektur harus memisahkan kernel, layanan ruang pengguna, driver, antarmuka, dan aplikasi; memakai kernel NUSANTARA sendiri; menyediakan kontrak antarmuka terdokumentasi; mengutamakan keamanan, pemulihan, dan pencatatan; mendukung Bahasa Indonesia; memprioritaskan x86_64 serta memungkinkan port ARM64; dan membedakan aplikasi asli dari aplikasi yang berjalan melalui lapisan kompatibilitas.

## 2. Keputusan arsitektur awal

| ID | Keputusan | Alasan dan batasan |
|---|---|---|
| ADR-001 | Kernel mandiri NUSANTARA | Linux, Windows, atau XNU tidak menjadi kernel induk. |
| ADR-002 | Kernel modular dengan batas subsistem tegas | Memudahkan pengujian; pemindahan layanan ke ruang pengguna dilakukan setelah IPC dan isolasi stabil. |
| ADR-003 | x86_64 sebagai target boot pertama | Validasi awal melalui QEMU; bukan klaim dukungan semua PC. |
| ADR-004 | HAL memisahkan arsitektur CPU dari subsistem kernel | Memungkinkan port ARM64 tanpa mencampur kode spesifik CPU. |
| ADR-005 | Driver dikelompokkan menurut kelas perangkat dan tingkat kepercayaan | Driver berisiko tinggi dibatasi; driver ruang pengguna dipertimbangkan bila model DMA/interrupt memungkinkan. |
| ADR-006 | Layanan sistem utama berjalan di ruang pengguna | Kegagalan layanan lebih mudah diisolasi; jalur kritis boot tetap minimal. |
| ADR-007 | API sistem dan ABI memiliki versi | Mencegah ketergantungan pada detail privat kernel. |
| ADR-008 | Desktop dibangun di atas layanan grafis dan compositor | Memisahkan tampilan, pengelolaan jendela, dan aplikasi. |
| ADR-009 | Paket aplikasi asli memakai format .NAS | Manifes, penerbit, versi, dependensi, izin, dan tanda tangan; ekstensi bukan bukti keamanan. |
| ADR-010 | Kompatibilitas lintas platform adalah subsistem terpisah | Setiap format memerlukan loader/runtime/API dan pengujian khusus. |

Keputusan dapat direvisi melalui perubahan arsitektur yang menyertakan alasan, dampak, migrasi, dan tes penerimaan.

## 3. Diagram lapisan sistem

~~~text
+--------------------------------------------------------------+
| APLIKASI: bawaan | .NAS asli | aplikasi kompatibilitas       |
+--------------------------------------------------------------+
| SDK | API aplikasi | GUI Toolkit | Runtime | Bahasa NUSANTARA |
+--------------------------------------------------------------+
| DESKTOP / MOBILE: Shell | Window Manager | Compositor | Input |
+--------------------------------------------------------------+
| LAYANAN: init | akun | berkas | jaringan | audio | paket      |
| konfigurasi | pencatatan | pembaruan | keamanan              |
+--------------------------------------------------------------+
| KONTRAK KERNEL–USERLAND: syscall ABI | IPC | shared memory    |
+--------------------------------------------------------------+
| NUSANTARA KERNEL: scheduler | memori | proses/thread | IPC    |
| interrupt | timer | sinkronisasi | objek kernel | keamanan   |
+--------------------------------------------------------------+
| HAL + DRIVER: CPU | ACPI/UEFI | PCI | storage | USB | input   |
| display | audio | jaringan | daya                              |
+--------------------------------------------------------------+
| PERANGKAT KERAS / FIRMWARE: x86_64 awal; ARM64 menyusul       |
+--------------------------------------------------------------+
~~~

Lapisan adalah model logis. Pada tahap bring-up beberapa subsistem boleh berada dalam satu image atau proses, tetapi tanggung jawab dan kontrak antarmukanya tetap dipisahkan.

## 4. Komponen dan tanggung jawab

| Komponen | Tanggung jawab | Batas tanggung jawab |
|---|---|---|
| Firmware dan bootloader | Memuat image, memeriksa parameter boot, menyerahkan kendali | Tidak mengelola desktop atau aplikasi |
| Kernel | CPU, memori, proses, thread, interrupt, syscall, sinkronisasi | Tidak memuat logika UI |
| HAL | Abstraksi CPU, timer, interrupt controller, platform | Tidak menyediakan API aplikasi tingkat tinggi |
| Driver | Kendali kelas perangkat dan validasi permintaan I/O | Tidak mengelola akun atau UI |
| Init/supervisor | Memulai, memantau, dan memulai ulang layanan | Tidak menjalankan logika aplikasi dengan hak kernel |
| VFS | Namespace berkas, mount, izin, operasi file generik | Tidak mengimplementasikan filesystem dalam UI |
| Penyimpanan | Layanan blok, filesystem konkret, cache dan pemeriksaan | Tidak melewati izin VFS |
| IPC | Kanal komunikasi proses, identitas pengirim, hak objek | Tidak menyediakan jalur tanpa autentikasi |
| Jaringan | Koneksi, protokol, DNS, socket API, kebijakan firewall | Tidak menyimpan kredensial secara terbuka |
| Grafis | Buffer tampilan, compositor, input routing, jendela | Tidak mengakses memori aplikasi tanpa pemeriksaan |
| Package Manager | Validasi manifes, tanda tangan, dependensi, izin, pemasangan | Tidak menjalankan paket sebelum verifikasi |
| Keamanan | Identitas, kapabilitas, kebijakan akses, audit | Tidak memberi hak luas secara default |
| Desktop Shell | Panel, menu, notifikasi, launcher, sesi | Tidak mengakses perangkat keras langsung |
| SDK/runtime | API stabil, pustaka, format paket, alat bangun/debug | Tidak menganggap detail privat kernel sebagai API publik |

## 5. Batas kepercayaan dan keamanan

1. **Ruang kernel:** hanya kode yang membutuhkan hak istimewa. Masukan syscall dan parameter driver wajib divalidasi.
2. **Ruang layanan sistem:** setiap layanan memiliki identitas dan kapabilitas minimum.
3. **Ruang aplikasi:** aplikasi tanpa hak istimewa secara default, dengan sandbox, namespace, dan izin eksplisit.
4. **IPC:** periksa identitas pengirim, hak objek, panjang pesan, versi protokol, dan kondisi galat.
5. **Paket:** verifikasi tanda tangan dan hash sebelum pemasangan; sumber tidak tepercaya tidak memperoleh hak istimewa.
6. **Pembaruan:** verifikasi image dan metadata; kegagalan harus memiliki jalur pemulihan yang diuji.
7. **Rahasia:** kredensial tidak dicatat ke log biasa; audit menghindari data sensitif.
8. **Kegagalan:** layanan yang gagal dilaporkan dan, jika aman, dimulai ulang tanpa menjatuhkan kernel.

## 6. Alur boot yang direncanakan

~~~text
Daya menyala
  -> Firmware (UEFI pada platform sasaran)
  -> Pemuat boot NUSANTARA
       -> validasi konfigurasi dan image
       -> pilih entri boot / mode pemulihan
  -> Inisialisasi kernel
       -> CPU dan tabel memori
       -> allocator fisik dan virtual
       -> interrupt controller dan timer
       -> scheduler awal dan objek kernel
  -> Temukan root filesystem dan mount
  -> Mulai init/supervisor
       -> pencatatan dan konfigurasi
       -> perangkat dan penyimpanan
       -> keamanan dan akun
       -> grafis dan input
  -> Login / sesi pengguna
  -> Desktop NUSANTARA dan aplikasi
~~~

Jika langkah kritis gagal, sistem menampilkan kode kegagalan yang dapat ditelusuri dan masuk ke mode pemulihan aman. Boot sukses dibuktikan dengan sentinel/log yang ditetapkan serta pemeriksaan layanan minimum, bukan hanya emulator yang tidak crash.

## 7. Kontrak antarmuka utama

| Kontrak | Pemilik | Konsumen | Aturan |
|---|---|---|---|
| Boot Handoff | Bootloader/platform | Kernel | Struktur parameter berversi; alamat, ukuran, dan rentang memori divalidasi. |
| HAL Interface | HAL | Subsistem kernel | Operasi spesifik platform diisolasi. |
| Driver Interface | Kernel device manager | Driver | Identitas perangkat, lifecycle, I/O, interrupt, DMA, dan galat didefinisikan. |
| System Call ABI | Kernel | Runtime/layanan | Nomor syscall, tipe, hak akses, dan kode galat stabil serta berversi. |
| IPC Protocol | IPC core | Layanan | Pesan bertipe, batas ukuran, timeout, identitas, dan kapabilitas. |
| VFS API | Kernel/layanan FS | Layanan dan aplikasi | Semantik file, izin, mount, dan galat konsisten. |
| Graphics API | Layanan grafis | Compositor/toolkit | Format buffer, sinkronisasi, input, dan lifecycle terdokumentasi. |
| App Manifest | Package Manager | Pembuat paket/OS | Skema berversi, izin eksplisit, dependensi terikat versi, identitas penerbit. |
| Update Metadata | Update service | Bootloader/Package Manager | Tanda tangan, versi, hash, kompatibilitas, dan rollback. |

Perubahan ABI yang tidak kompatibel harus menaikkan versi, menyediakan masa transisi atau adaptor, serta memiliki tes kompatibilitas.

## 8. Struktur repositori yang dituju

Struktur berikut adalah batas logis, bukan perintah untuk membuat direktori kosong atau memindahkan kode secara massal. Inventaris file dan dependensi harus dilakukan sebelum refactor.

~~~text
kernel/
  arch/x86_64/       # entry, context switch, paging, interrupt
  arch/arm64/        # saat port ARM64 dimulai
  core/              # scheduler, process, thread, syscall
  mm/                # allocator, virtual memory
  ipc/               # IPC dan kapabilitas
  drivers/           # driver kernel yang diperlukan
hal/
  include/
  platform/
boot/
  loader/
  config/
userland/
  init/
  services/
  libraries/
filesystem/
  vfs/
  drivers/
graphics/
  display/
  compositor/
  window-manager/
desktop/
  shell/
  settings/
  file-manager/
applications/
  system/
  compatibility/
packages/
  manifest/
  manager/
sdk/
  api/
  toolkit/
  runtime/
tests/
  unit/
  integration/
  boot/
  security/
docs/
  arsitektur/
~~~

## 9. Strategi implementasi bertahap

| Urutan | Hasil yang dibangun | Gerbang verifikasi |
|---|---|---|
| A | Build kernel freestanding x86_64 dan artefak yang dapat diperiksa | Build dapat diulang, ELF valid, simbol entry terverifikasi |
| B | Boot QEMU, serial log, jalur panic | Sentinel boot benar; kegagalan menghasilkan log |
| C | Memori fisik/virtual, interrupt, timer | Unit dan integrasi; bukan mock saja |
| D | Scheduler, thread, syscall, user mode | Isolasi privilege dan tes akses ilegal |
| E | IPC dan layanan init | Komunikasi proses dengan autentikasi dan batas pesan |
| F | VFS dan penyimpanan persisten | Baca/tulis, izin, mount, crash/error path |
| G | Driver input/display dasar dan grafis | Uji target QEMU dengan batasan tercatat |
| H | Login, desktop, pengelola berkas, pengaturan | Skenario pengguna otomatis dan manual |
| I | Package Manager dan format NAS | Paket sah, rusak, tanda tangan salah, izin berlebihan |
| J | Port perangkat fisik dan ARM64 | Matriks perangkat, log, regresi, hasil uji nyata |

Urutan ini adalah ketergantungan teknis, bukan janji waktu atau status implementasi.

## 10. Kebijakan kompatibilitas aplikasi

Semua aplikasi tampil dalam satu Manajemen Aplikasi dengan label asal dan status dukungan, tetapi backend tetap terpisah:
- NUSANTARA: format .NAS, API dan runtime asli.
- Linux: ELF dan ABI/pustaka yang benar-benar diimplementasikan.
- Windows: PE/COFF dan API Win32/NT yang benar-benar diimplementasikan.
- Android: APK/DEX, ART, Bionic, framework dan layanan yang diperlukan.
- macOS: Mach-O, ABI dan framework yang dapat diimplementasikan secara sah.

Setiap backend wajib memiliki daftar fitur, model isolasi, dependensi, arsitektur CPU, tes aplikasi nyata, dan status **direncanakan / eksperimental / teruji terbatas / terverifikasi**. Integrasi telepon Android eksternal melalui USB/Wi-Fi adalah konektivitas perangkat, bukan menjalankan APK secara native.

## 11. Pengujian arsitektur dan definisi selesai

- [x] Lapisan dan tanggung jawab utama ditetapkan.
- [x] Batas kernel, HAL, driver, layanan, desktop, dan aplikasi dijelaskan.
- [x] Keputusan arsitektur awal memiliki alasan dan batasan.
- [x] Alur boot dari firmware sampai desktop digambarkan.
- [x] Kontrak ABI, IPC, driver, VFS, grafis, paket, dan pembaruan didaftarkan.
- [x] Batas kepercayaan dan prinsip keamanan ditentukan.
- [x] Strategi implementasi serta gerbang verifikasi disusun.
- [x] Ketergantungan pada OS lain sebagai kernel induk dilarang secara eksplisit.

## 12. Gerbang menuju Tahap 3

Tahap 3 adalah **perancangan kernel inti dan antarmuka perangkat keras** secara rinci. Hasil wajib:
1. spesifikasi entry point dan boot handoff x86_64;
2. peta memori awal dan aturan kepemilikan halaman;
3. model interrupt, timer, dan exception;
4. rancangan allocator fisik/virtual;
5. antarmuka HAL dan device discovery;
6. strategi build freestanding dan artefak boot;
7. tes unit, integrasi, dan negatif awal.

## 13. Catatan status yang jujur

**Tahap 2 selesai pada tingkat desain dan dokumentasi.** Belum ada klaim bahwa seluruh arsitektur telah diwujudkan dalam kode, semua driver tersedia, desktop dapat boot dari kernel mandiri, atau kompatibilitas aplikasi lintas platform sudah berjalan. Bukti tersebut harus dihasilkan pada tahap implementasi dan pengujian berikutnya.
