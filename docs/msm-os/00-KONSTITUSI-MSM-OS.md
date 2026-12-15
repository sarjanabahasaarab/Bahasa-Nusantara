# Konstitusi Muhammad Sibro Malisi OS (MSM OS)

- **Status:** Ditetapkan sebagai arah produk dan aturan arsitektur awal
- **Versi:** 1.0.0
- **Tanggal:** 16 Desember 2026
- **Repositori kerja saat ini:** `sarjanabahasaarab/Bahasa-Nusantara`
- **Ruang lingkup:** identitas produk, kedaulatan teknis, tata bahasa, arsitektur, dan tata kelola

## Mukadimah

Muhammad Sibro Malisi OS (MSM OS) adalah proyek ekosistem komputasi mandiri yang dirancang, dikembangkan, diuji, dan dipelihara secara terbuka. Bahasa Indonesia menjadi bahasa utama manusia untuk mengoperasikan sistem, memprogram, membuat antarmuka, membaca dokumentasi, dan mengembangkan aplikasi.

MSM OS bukan distribusi Linux, turunan Windows, modifikasi macOS, ataupun Android yang diberi tema baru. Kernel dan layanan inti harus memiliki implementasi serta jalur boot sendiri. Perangkat lunak pihak ketiga dan standar terbuka boleh digunakan secara terukur sebagai alat bantu atau implementasi pendukung, tetapi tidak boleh menyamarkan ketergantungan pada kernel sistem operasi lain.

## Pasal 1 — Identitas dan tujuan

1. Nama resmi: **Muhammad Sibro Malisi Operating System**.
2. Nama singkat: **MSM OS**.
3. Bahasa sistem utama: **Bahasa Indonesia**.
4. Bahasa pemrograman sistem dan aplikasi resmi: **Bahasa MSM**, yang dikembangkan sebagai bahasa tersendiri.
5. Bahasa visual: **MSM Visual**, editor pemrograman visual native.
6. Tujuan produk: komputer pribadi, laptop, tablet, dan telepon pintar yang perangkat kerasnya didukung.

## Pasal 2 — Kedaulatan teknologi

1. Kernel MSM OS harus merupakan kernel mandiri yang dapat dibangun dan di-boot tanpa kernel Linux, Windows, XNU/macOS, atau kernel Android sebagai induk.
2. Layanan inti, antarmuka sistem, format paket aplikasi, API sistem, dan perkakas pengembangan harus memiliki spesifikasi serta implementasi yang dapat diaudit.
3. Penggunaan UEFI, ACPI, PCI/PCIe, USB, ELF, protokol jaringan, standar Unicode, dan spesifikasi terbuka lain diperbolehkan.
4. Komponen pihak ketiga wajib dicatat asal, versi, lisensi, fungsi, permukaan serangan, dan strategi penggantiannya.
5. Toolchain pembangun boleh berjalan pada sistem operasi host lain. Hal ini tidak menjadikan hasil MSM OS sebagai turunan OS host.
6. Klaim “native”, “mandiri”, “kompatibel”, dan “siap produksi” wajib didukung bukti build dan pengujian yang sesuai.

## Pasal 3 — Bahasa Indonesia sebagai bahasa utama

1. Antarmuka pengguna, pengaturan, installer, pesan kesalahan, dokumentasi resmi, CLI, API yang ditujukan kepada pengembang, dan aplikasi bawaan mengutamakan Bahasa Indonesia.
2. Kata kunci Bahasa MSM, nama konstruksi inti, diagnostik, serta pustaka standar ditetapkan melalui spesifikasi formal.
3. Identifier teknis, simbol ABI, nama register CPU, instruksi mesin, nama standar, dan istilah interoperabilitas boleh mempertahankan ejaan internasional jika diperlukan untuk ketepatan teknis.
4. Istilah asing yang muncul di antarmuka harus memiliki padanan atau penjelasan Bahasa Indonesia.
5. “100% Bahasa Indonesia” adalah sasaran bahasa manusia dan lapisan ekspresi pengembangan; bukan klaim bahwa kode mesin CPU, firmware, atau seluruh protokol dunia dapat diubah menjadi Bahasa Indonesia.

## Pasal 4 — Arsitektur dan sasaran perangkat

1. Arsitektur awal yang diprioritaskan: **x86-64** untuk PC dan laptop.
2. Arsitektur berikutnya: **ARM64**, dengan dukungan per papan/perangkat yang dinyatakan secara eksplisit.
3. Tablet dan telepon pintar menjadi sasaran setelah boot chain, driver layar/sentuh, penyimpanan, jaringan, audio, daya, dan keamanan perangkat terkait tersedia.
4. Satu image tidak boleh diklaim berjalan di semua perangkat tanpa matriks kompatibilitas perangkat yang teruji.
5. Arsitektur kernel, HAL, driver, ABI kernel-pengguna, dan layanan ruang pengguna harus memiliki batas tanggung jawab yang terdokumentasi.

## Pasal 5 — Bahasa MSM dan MSM Visual

1. Bahasa MSM dikembangkan sebagai bahasa pemrograman tersendiri, bukan sekadar penggantian kata kunci pada bahasa lain.
2. Implementasi harus mencakup spesifikasi tata bahasa, lexer, parser, AST, pemeriksaan tipe, diagnostik, eksekusi atau kompilasi, pustaka standar, dan rangkaian pengujian.
3. Target jangka panjang meliputi pemrograman aplikasi, perkakas sistem, driver terpilih, dan komponen OS yang sesuai.
4. MSM Visual harus menghasilkan proyek/kode MSM yang dapat dibaca, dibangun ulang, diuji, dan dikelola tanpa ketergantungan eksklusif pada editor visual.
5. Format sumber awal Bahasa MSM diusulkan berekstensi `.msm`; keputusan final harus diselaraskan dengan inventaris ekstensi yang sudah ada sebelum migrasi.

## Pasal 6 — Kompatibilitas lintas ekosistem

1. Kompatibilitas Windows, Linux, Android, dan macOS dikembangkan bertahap melalui loader, ABI, API, runtime, pustaka, layanan, dan pemetaan perilaku.
2. Kompatibilitas bukan bagian dari kernel induk dan tidak boleh mengubah MSM OS menjadi turunan sistem tersebut.
3. Setiap klaim harus menyebutkan format biner, API, versi, arsitektur, aplikasi uji, serta tingkat keberhasilan.
4. Kompatibilitas macOS harus memperhatikan lisensi, hak cipta, dan batasan teknis platform terkait.

## Pasal 7 — Keterbukaan, lisensi, dan tata kelola

1. Pengembangan dilakukan terbuka melalui issue, proposal desain, branch, Pull Request, peninjauan sejawat, dan bukti CI.
2. Lisensi yang berlaku pada repositori saat penetapan ini adalah **Apache License 2.0**. Perubahan lisensi memerlukan keputusan eksplisit pemilik proyek dan kajian hukum; dokumen ini tidak mengubah lisensi.
3. Tidak ada kontribusi yang boleh menimpa pekerjaan kontributor lain tanpa koordinasi dan peninjauan.
4. Perubahan arsitektur besar, ABI, format berkas, tata bahasa, model keamanan, atau lisensi wajib melalui proposal keputusan teknis.
5. Penggabungan ke cabang utama harus melalui Pull Request dan pemeriksaan yang relevan. Perlindungan cabang harus diverifikasi melalui pengaturan GitHub, bukan hanya dinyatakan dalam dokumen.

## Pasal 8 — Kebenaran teknis dan status pekerjaan

Setiap komponen wajib diberi salah satu status:
- **DIRANCANG** — baru berupa gagasan atau spesifikasi.
- **DIIMPLEMENTASIKAN** — kode tersedia, belum tentu teruji penuh.
- **LULUS UJI OTOMATIS** — tes yang ditetapkan berhasil pada commit yang disebut.
- **TERUJI QEMU/EMULATOR** — berjalan pada lingkungan virtual yang disebut.
- **TERUJI PERANGKAT FISIK** — berjalan pada model perangkat dan revisi yang disebut.
- **SIAP RILIS** — seluruh gerbang rilis dan keamanan yang ditetapkan terpenuhi.

Dokumentasi, simulasi, mock, keberadaan berkas, atau keberhasilan satu workflow tidak boleh dianggap sebagai bukti fitur produksi tanpa pemeriksaan yang sesuai.

## Pasal 9 — Perubahan konstitusi

Perubahan konstitusi harus mencantumkan alasan, dampak kompatibilitas, alternatif, rencana migrasi, risiko keamanan, dan persetujuan pemilik proyek. Riwayat versi harus dipertahankan.

## Ketentuan transisi repositori

Repositori kerja yang ada bernama **Bahasa-Nusantara** dan telah memuat bahasa pemrograman NUSANTARA, dokumentasi, toolchain, eksperimen kernel x86-64/ARM64, serta banyak pekerjaan fase OS. Konstitusi MSM OS ini menetapkan arah identitas produk baru, tetapi **tidak otomatis mengganti nama, menghapus, atau memindahkan kode yang ada**.

Sampai keputusan migrasi tersendiri disetujui:
- Pertahankan riwayat Git, cabang aktif, PR, issue, artefak, dan kontribusi yang sudah ada.
- Perlakukan NUSANTARA sebagai nama proyek/komponen pendahulu yang sudah ada.
- Audit pemetaan komponen NUSANTARA ke MSM OS sebelum penggantian nama.
- Jangan mengganti ekstensi, kata kunci, ABI, API, lisensi, atau format paket secara massal.
- Lakukan migrasi melalui PR kecil, dapat dibatalkan, dan disertai uji kompatibilitas.

Konstitusi ini menetapkan arah produk MSM OS; ia tidak menyatakan bahwa seluruh target di atas telah selesai diimplementasikan.
