# Konstitusi Produk NUSANTARA OS

> Dokumen persyaratan produk yang mengikat arah arsitektur, implementasi, pengujian, dokumentasi, dan keputusan rilis NUSANTARA OS.

## 1. Tujuan utama

NUSANTARA OS dibangun agar masyarakat Indonesia dapat menggunakan, memahami, membuat program, dan mengembangkan teknologi komputer melalui ekosistem yang mengutamakan Bahasa Indonesia.

NUSANTARA OS bukan sekadar sistem operasi asing yang diterjemahkan. Produk ini harus memiliki kernel dan layanan inti sendiri, bahasa pemrograman Nusantara, perangkat pengembangan, API, aplikasi asli, serta lapisan kompatibilitas untuk aplikasi dari ekosistem lain.

Keberhasilan produk diukur dari kemampuan nyata pengguna untuk:
1. memasang, menjalankan, mengelola, dan memulihkan sistem;
2. memahami antarmuka dan bantuan dalam Bahasa Indonesia;
3. membuat program dari tingkat pemula hingga sistem tingkat lanjut;
4. membangun dan memasang aplikasi untuk NUSANTARA OS;
5. menjalankan aplikasi lintas ekosistem yang telah dinyatakan kompatibel dan diuji;
6. mempelajari, memodifikasi, dan berkontribusi pada teknologi secara aman.

## 2. Bahasa Indonesia sebagai bahasa utama

Bahasa Indonesia adalah bahasa utama dan bawaan untuk pengalaman pengguna dan alur kerja pengembangan resmi.

Cakupan wajib:
- proses pemasangan, boot awal, login, desktop, pengaturan, dan pemulihan;
- menu, tombol, dialog, notifikasi, pesan kesalahan, dan dokumentasi pengguna;
- terminal, perintah administrasi, bantuan, dan pesan keluaran;
- editor, panduan, contoh program, diagnostik, dan dokumentasi SDK;
- pengelola aplikasi, pemasangan paket, pembaruan, dan izin aplikasi;
- aplikasi bawaan dan portal pengembang resmi.

### 2.1 Bahasa pemrograman Nusantara

Bahasa pemrograman Nusantara harus menjadi jalur utama untuk mengembangkan aplikasi dan komponen NUSANTARA OS. Sintaks, kata kunci, diagnostik, dokumentasi, contoh, pustaka standar, dan alat bantu belajar harus dirancang agar dapat dipelajari dalam Bahasa Indonesia.

Bahasa pemrograman ini harus berkembang dari bahasa yang dapat dipakai pemula menjadi alat yang layak untuk aplikasi profesional dan komponen sistem. Kebutuhannya mencakup compiler, runtime, pustaka standar, pengelola paket, debugger, formatter, linter, dokumentasi API, dan SDK yang terintegrasi.

### 2.2 Batas teknis yang jujur

Target Bahasa Indonesia menyeluruh berlaku pada pengalaman pengguna dan alur kerja resmi. NUSANTARA OS tidak boleh merusak interoperabilitas dengan menerjemahkan nama instruksi CPU, format berkas, protokol jaringan, standar terbuka, simbol ABI, atau nama API eksternal yang diwajibkan spesifikasinya.

Istilah teknis internasional yang tidak dapat diganti harus dijelaskan dalam Bahasa Indonesia. Istilah tersebut bukan alasan untuk menjadikan bahasa asing sebagai bahasa antarmuka atau bahasa pemrograman utama.

## 3. Kemandirian sistem

- Kernel NUSANTARA dan layanan inti harus berjalan tanpa menjadikan kernel sistem operasi lain sebagai kernel induk.
- Sistem harus memiliki ABI ruang pengguna, model proses, manajemen memori, sistem berkas, keamanan, jaringan, driver, dan antarmuka perangkat yang terdokumentasi.
- Dukungan x86-64 dan ARM64 dibangun dan diuji sebagai target yang berbeda; klaim dukungan perangkat harus menyebut model atau konfigurasi yang benar-benar diuji.
- Aplikasi asli NUSANTARA adalah jalur utama karena dapat memanfaatkan API, keamanan, dan pengalaman sistem secara langsung.
- Komponen pihak ketiga dan standar terbuka boleh digunakan jika lisensi, keamanan, pemeliharaan, dan integrasinya telah ditinjau.

## 4. Kompatibilitas lintas ekosistem

NUSANTARA OS harus menyediakan lapisan kompatibilitas terpisah untuk aplikasi dari:
- Linux: ELF, ABI syscall, pustaka, dan layanan yang diperlukan aplikasi sasaran;
- Windows: PE/COFF dan subset API Win32/NT yang ditentukan dan diuji;
- Android: APK/DEX, ART, Bionic, Android Framework, model izin, serta jembatan layanan dan perangkat;
- macOS: Mach-O, ABI Darwin, framework, runtime, layanan, dan batasan hukum/lisensi terkait.

Dukungan tidak boleh disamakan dengan sekadar mengenali ekstensi berkas atau berhasil memuat header. Setiap ekosistem memerlukan loader, ABI/API, pustaka, runtime atau layanan yang sesuai, model keamanan, dan pengujian aplikasi nyata.

Kompatibilitas dapat memakai penerjemah instruksi, lapisan API, lingkungan terisolasi, atau mesin virtual bila memang diperlukan. Pilihan teknis harus mempertimbangkan keamanan, kinerja, lisensi, dan pengalaman pengguna. Menjalankan Android secara langsung tetap memerlukan runtime dan layanan Android; istilah "tanpa emulator" tidak berarti tanpa lapisan kompatibilitas.

Tidak ada janji bahwa seluruh aplikasi akan berjalan. Aplikasi dengan ketergantungan driver kernel, DRM, anti-cheat, layanan proprietari, perangkat keras khusus, atau arsitektur CPU yang tidak didukung dapat tidak kompatibel.

### 4.1 Tingkat bukti kompatibilitas

| Tingkat | Bukti minimum |
|---|---|
| K0 — Belum dimulai | Belum ada implementasi yang dapat diuji. |
| K1 — Format dikenali | Manifest/header dibaca dan berkas rusak ditolak dengan aman. |
| K2 — Loader berjalan | Biner dimuat pada target yang disebutkan. |
| K3 — API dasar | API dan layanan prioritas bekerja melalui uji otomatis. |
| K4 — Aplikasi terpilih | Aplikasi nyata dan fitur yang dinyatakan lulus uji. |
| K5 — Profil luas | Kumpulan aplikasi/versi lulus regresi berulang dan dipublikasikan. |

Setiap hasil harus mencatat nama dan versi aplikasi, hash artefak, arsitektur, versi NUSANTARA OS/commit, perangkat atau mesin virtual, langkah uji, log, fitur yang berhasil, serta batasan. Status yang diizinkan: PASS, PARTIAL, FAIL, BLOCKED, atau NOT_TESTED.

## 5. Pengembang untuk semua tingkat kemampuan

NUSANTARA OS harus menyediakan jalur belajar dan pembuatan perangkat lunak yang saling terhubung:
1. pemrograman visual berbasis blok untuk pemula;
2. editor dan bahasa pemrograman Nusantara untuk pembelajaran serta aplikasi umum;
3. SDK, pustaka, API, debugger, pengujian, dan pembangun aplikasi untuk pengembang profesional;
4. alat tingkat lanjut untuk membuat layanan sistem, driver, runtime, compiler, dan komponen kernel sesuai model keamanan.

Semua jalur tersebut harus menghasilkan artefak yang dapat diuji dan dipasang melalui mekanisme resmi. Pemrograman visual bukan pengganti bahasa pemrograman; keduanya merupakan pintu masuk yang saling melengkapi.

## 6. Keamanan dan kepercayaan

- Aplikasi berjalan dengan hak minimum dan isolasi proses.
- Izin sensitif harus jelas, dapat ditinjau, dan dapat dicabut.
- Paket dan pembaruan harus memiliki verifikasi integritas dan tanda tangan.
- Loader harus menolak masukan rusak, ukuran/offset di luar batas, integer overflow, dan pelanggaran izin memori.
- Fitur berisiko seperti penghapusan, pemformatan, perubahan partisi, dan administrasi sistem memerlukan otorisasi serta konfirmasi yang sesuai.
- Kompatibilitas tidak boleh mematikan sandbox atau melemahkan keamanan demi membuat aplikasi berjalan.

## 7. Gerbang penerimaan produk

Fitur tidak dianggap selesai hanya karena dokumen, mock, simulator, parser, atau unit test tersedia. Setiap klaim harus menyebut tingkat bukti yang benar.

| Area | Kriteria penerimaan |
|---|---|
| Bahasa Indonesia | Alur pengguna resmi, bantuan, pesan sistem, dan dokumentasi inti tersedia dalam Bahasa Indonesia; istilah standar asing diberi penjelasan. |
| Kernel dan boot | Boot berulang pada target yang disebutkan, diagnostik dapat direproduksi, dan kegagalan ditangani aman. |
| Userland | Proses pengguna, syscall, sistem berkas persisten, layanan inti, dan model izin bekerja terintegrasi. |
| Desktop | Sesi grafis, input, pengelola jendela, aplikasi bawaan, dan pemulihan bekerja pada perangkat yang dinyatakan. |
| Pengembangan | Pengguna dapat menulis, memeriksa, membangun, menjalankan, menguji, dan mengemas aplikasi Nusantara melalui alur resmi. |
| Kompatibilitas | Matriks aplikasi nyata tersedia untuk setiap ekosistem yang diklaim didukung. |
| Distribusi | Instalasi, pembaruan bertanda tangan, pemulihan, dan rollback diuji. |
| Kualitas | CI, uji negatif, uji regresi, audit keamanan, dan bukti perangkat/mesin virtual dilaporkan tanpa klaim berlebihan. |

## 8. Aturan pelaksanaan untuk semua phase

### 8.1 Batas host pengembangan dan sistem target

- Kode yang berjalan pada host pengembangan (misalnya Linux, Windows, atau macOS) harus dipisahkan secara eksplisit dari kode yang berjalan pada NUSANTARA OS hasil boot.
- Adapter host seperti `nmcli`, `wpctl`, `brightnessctl`, POSIX API, atau pustaka desktop host hanya boleh dipakai untuk pengujian, simulasi, bring-up, atau alat pengembangan yang diberi label jelas. Adapter tersebut bukan layanan inti NUSANTARA OS dan tidak boleh menjadi dependensi wajib image rilis mandiri.
- Setiap fitur perangkat keras harus memiliki kontrak layanan NUSANTARA yang independen dari nama perintah host. Implementasi target harus memakai driver/HAL dan layanan NUSANTARA sendiri atau komponen standar yang diaudit dan dipaketkan secara eksplisit.
- Build target harus membuktikan bahwa kernel dan userland NUSANTARA tidak memerlukan kernel Linux/Windows/macOS/Android sebagai induk. Build host boleh memakai toolchain host, tetapi hasil target harus dapat diuji melalui boot mandiri pada QEMU/perangkat yang disebutkan.
- Semua dependensi wajib dicatat dalam inventaris: komponen, versi, lisensi, fungsi, apakah build-time atau runtime, target arsitektur, dan rencana penggantian/port bila berasal dari OS host.
- Kompatibilitas aplikasi lintas ekosistem harus berjalan di atas ABI dan layanan NUSANTARA. Jangan menyamakan penggunaan tool host saat membangun dengan ketergantungan runtime pada OS host.

### 8.2 Gerbang bahasa Indonesia

- Setiap fitur baru wajib menyediakan nama menu, label, bantuan, pesan sukses/gagal, dan dokumentasi pengguna dalam Bahasa Indonesia.
- Perintah administrasi resmi menggunakan kata kerja dan nama opsi Bahasa Indonesia yang konsisten. Alias teknis internasional boleh disediakan untuk interoperabilitas, tetapi bukan satu-satunya antarmuka.
- Compiler, debugger, SDK, terminal, dan dokumentasi bahasa Nusantara harus memiliki diagnostik dan contoh berbahasa Indonesia.
- Nama protokol, format biner, instruksi CPU, simbol ABI, dan API pihak ketiga tetap mengikuti spesifikasi aslinya; antarmuka pengguna harus menjelaskan artinya dalam Bahasa Indonesia.
- Tambahkan pemeriksaan lokalisasi untuk string UI dan pengujian perintah pada setiap phase yang mengubah pengalaman pengguna.

1. Audit dependensi dan implementasi sebelum menambah fitur; cari celah nyata, bukan sekadar menambah nomor phase.
2. Prioritaskan perbaikan kerusakan, keamanan, integrasi, dan kemampuan yang dibutuhkan untuk membuat OS dapat di-boot dan digunakan.
3. Perubahan dilakukan pada branch kerja terpisah dan melalui Pull Request agar tidak menimpa pekerjaan kontributor lain.
4. Jangan menghapus berkas sebelum seluruh pemakai, pengujian, riwayat, dan penggantinya diperiksa.
5. Setiap perubahan kode harus disertai pengujian yang relevan dan dokumentasi.
6. Jangan menonaktifkan tes atau melonggarkan pemeriksaan untuk memperoleh status lulus.
7. Jangan menggabungkan Pull Request tanpa pemeriksaan dan persetujuan yang sesuai.
8. Laporkan dengan jelas apa yang sudah diimplementasikan, apa yang baru dirancang, apa yang gagal, dan apa yang belum diuji.
9. Jika dua pekerjaan saling bergantung, kerjakan dalam urutan yang menjaga integritas ABI, kernel, dan antarmuka publik.
10. Keputusan arsitektur harus selalu mengarah pada produk yang dapat dipakai, dikembangkan, dipelihara, dan dipercaya masyarakat.

## 9. Ukuran keberhasilan akhir

NUSANTARA OS berhasil ketika masyarakat dapat memasang dan menggunakan sistem operasi mandiri ini, mengoperasikannya dalam Bahasa Indonesia, membuat aplikasi dengan bahasa dan alat pengembangan Nusantara, serta menjalankan kumpulan aplikasi lintas ekosistem yang telah dinyatakan kompatibel dan dibuktikan melalui pengujian.

Tujuan akhirnya bukan membuat pengguna sekadar memakai teknologi, melainkan memungkinkan masyarakat Indonesia menjadi pencipta, pengembang, dan pemilik kemampuan teknologinya sendiri.
