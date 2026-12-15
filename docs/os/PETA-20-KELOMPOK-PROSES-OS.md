# Peta Induk 20 Kelompok Proses NUSANTARA OS

> Dokumen pemetaan lintas fase. Dokumen ini mengelompokkan pekerjaan Phase 1–200 ke dalam 20 bidang proses agar dependensi, cakupan, dan bukti penyelesaian mudah diaudit. Pemetaan bukan pengganti roadmap fase dan bukan pernyataan bahwa seluruh target telah selesai.

## Tujuan

NUSANTARA OS dikembangkan sebagai sistem operasi mandiri dengan kernel dan userland sendiri, pengalaman pengguna berbahasa Indonesia, target PC x86-64 dan ARM64, serta jalur pengembangan mobile yang dibuktikan per perangkat. Peta ini menyatukan pekerjaan kernel, perangkat, desktop, aplikasi, bahasa pemrograman, kompatibilitas, distribusi, dan pemeliharaan.

## Aturan status

Setiap fase harus memiliki status terpisah:
- **RENCANA** — target dan kriteria penerimaan sudah ditentukan, implementasi belum dibuktikan.
- **BERJALAN** — ada perubahan kode atau integrasi yang sedang dikerjakan.
- **SELESAI LOKAL** — implementasi dan pengujian lokal yang relevan lulus.
- **TERUJI CI** — workflow terkait pada commit yang tepat lulus.
- **TERUJI QEMU** — perilaku boot/integrasi yang relevan dibuktikan di QEMU.
- **TERUJI PERANGKAT** — diuji pada model perangkat fisik yang disebutkan.
- **TERBATAS / TERHAMBAT** — ada bagian yang belum didukung atau menunggu dependensi.

Satu fase tidak boleh disebut selesai secara umum hanya berdasarkan dokumentasi, mock, simulasi, atau keberhasilan tes unit. Bukti QEMU tidak menggantikan bukti perangkat fisik. Status fase tetap mengikuti roadmap sumber dan laporan audit terbaru.

## Pemetaan 20 kelompok

| No. | Kelompok proses | Cakupan utama | Fase terkait (utama) |
|---:|---|---|---|
| 1 | Perencanaan dan arsitektur OS | visi produk, batas kernel, ABI, standar, dependensi, keputusan arsitektur | 1–5, 21, 48, 51, 60, 93, 181–200 |
| 2 | Kernel dan inti sistem | syscall, proses, thread, scheduler, IPC, memori, interrupt, init | 21, 43–50, 51–60 |
| 3 | Dukungan perangkat keras | firmware, HAL, bus, DMA, driver, perangkat target | 49, 61–70, 91–96 |
| 4 | Boot dan penyalaan | firmware, bootloader, pemuatan kernel, init, boot image, pemulihan boot | 48–50, 53, 61, 80, 91–92, 161–170 |
| 5 | Desktop dan antarmuka pengguna | framebuffer, compositor, window manager, shell grafis, toolkit, lokalisasi | 36, 71–80, 85, 94 |
| 6 | Sistem berkas dan penyimpanan | block I/O, partisi, filesystem persisten, VFS, file manager, metadata | 23, 64–65, 84, 90, 101–120, 161–170 |
| 7 | Jaringan dan konektivitas | Ethernet, TCP/IP, DNS/DHCP, Wi-Fi, Bluetooth, integrasi PC–ponsel | 35, 39, 68–69, 95, 141–150 |
| 8 | Sistem aplikasi dan paket | package manager, format NAS, dependensi, repositori, aplikasi bawaan, toko aplikasi | 16, 22, 27, 40–42, 86, 88–90, 101–120 |
| 9 | Bahasa pemrograman dan SDK | bahasa NUSANTARA, compiler, runtime, pustaka, IDE, debugger, SDK | 1–20, 25–30, 36–42, 43–47, 76, 88, 181–190 |
| 10 | Keamanan dan privasi | identitas, izin, isolasi, sandbox, secure boot, enkripsi, audit | 3, 31, 50, 56, 58, 81, 87, 98, 151–160, 191–200 |
| 11 | Pengaturan sistem | pusat pengaturan, inventaris perangkat/sistem, akun, tampilan, bahasa, jaringan, daya | 81, 85, 94, 151–160 |
| 12 | Multimedia | audio, video, gambar, kamera, mikrofon, pemutar dan pustaka media | 12, 67, 72, 78, 89, 101–120, 131–150 |
| 13 | Perangkat tambahan dan periferal | USB, HID, printer, scanner, perangkat input, layar eksternal, sensor | 62–67, 78–79, 95–96, 141–150 |
| 14 | Manajemen proses dan kinerja | multitasking, scheduler, resource accounting, profiler, latensi, stress/performance | 25, 46, 52–60, 171–180 |
| 15 | Kompatibilitas lintas platform | loader, ABI, API, pustaka, runtime, aplikasi uji Linux/Windows/macOS/Android | 121–150, 181–200 |
| 16 | Dukungan mobile | UI adaptif, ARM64, touch, sensor, layanan mobile, komunikasi PC–Mobile | 37–42, 91–96, 131–150 |
| 17 | Pembaruan dan pemulihan | update bertanda tangan, backup, rollback, recovery, OTA sesuai target | 42, 86, 97, 151–170 |
| 18 | Pengujian dan audit | unit, integrasi, CI, QEMU, fuzzing, regresi, uji perangkat, sertifikasi | 21, 24–25, 49–50, 60, 70, 80, 90, 98–100, 171–200 |
| 19 | Instalasi dan distribusi | build reproducible, image, ISO, installer, repositori, rilis, dokumentasi distribusi | 23–24, 40–42, 86, 90, 97, 100, 161–170, 181–200 |
| 20 | Pemeliharaan berkelanjutan | perbaikan bug, pembaruan dependensi, dokumentasi, dukungan, respons kerentanan, rilis | semua fase; gerbang akhir 191–200 |

Catatan: fase dapat muncul pada lebih dari satu kelompok karena satu perubahan sering melibatkan beberapa subsistem. Kolom “utama” menunjukkan tempat pengelolaan utamanya, bukan pembatasan kepemilikan kode.

## Hubungan dependensi antarkelompok

1. **Arsitektur (1)** menetapkan kontrak dan batas yang dipakai semua kelompok.
2. **Kernel (2), boot (4), dan perangkat keras (3)** membentuk fondasi agar sistem dapat menyala dan mengelola perangkat.
3. **Sistem berkas (6), jaringan (7), keamanan (10), dan manajemen kinerja (14)** menyediakan layanan dasar bagi userland.
4. **Desktop (5), pengaturan (11), multimedia (12), dan periferal (13)** membangun pengalaman penggunaan di atas layanan inti dan driver.
5. **Bahasa/SDK (9) dan sistem aplikasi (8)** menyediakan jalur pembuatan, pemasangan, dan pengelolaan aplikasi.
6. **Mobile (16) dan kompatibilitas (15)** memperluas target setelah kontrak kernel, layanan, API, dan perangkat stabil.
7. **Pembaruan/pemulihan (17), pengujian (18), distribusi (19), dan pemeliharaan (20)** berlaku lintas sistem; bukan pekerjaan yang boleh ditunda sampai akhir.

## Gerbang hasil per kelompok

| Kelompok | Bukti minimum sebelum dinyatakan memenuhi target |
|---|---|
| 1. Arsitektur | dokumen keputusan, diagram dependensi, ABI/API berversi, dan pemeriksaan konsistensi roadmap |
| 2. Kernel | build freestanding, boot/log serial, uji syscall/proses/memori/interrupt, dan fault isolation |
| 3. Perangkat keras | matriks model perangkat, driver yang benar-benar aktif, log enumerasi, dan uji fungsi |
| 4. Boot | boot berulang dari image yang dibuat, validasi artefak, log boot, serta jalur pemulihan |
| 5. Desktop | sesi grafis nyata di target yang dinyatakan, input, jendela, fokus, dan uji aksesibilitas dasar |
| 6. Sistem berkas | baca/tulis persisten, konsistensi setelah restart, uji izin, kegagalan I/O, dan pemulihan |
| 7. Jaringan | koneksi dan transfer nyata pada perangkat/virtual target, uji protokol, timeout, dan kegagalan |
| 8. Aplikasi | instalasi/hapus/pembaruan, verifikasi paket, dependensi, izin, rollback, dan aplikasi uji |
| 9. Bahasa/SDK | proyek contoh dibangun dan dijalankan, tes compiler/tooling, dokumentasi Indonesia |
| 10. Keamanan | threat model, uji negatif, batas hak akses, audit dependensi, dan penanganan kerentanan |
| 11. Pengaturan | perubahan setting tersimpan, berlaku pada layanan yang tepat, dan pulih setelah restart |
| 12. Multimedia | perangkat dan format yang didukung diuji dengan bukti output/input aktual |
| 13. Periferal | daftar perangkat yang diuji, driver, operasi normal, hotplug, dan penanganan kegagalan |
| 14. Kinerja | baseline terukur, beban berulang, penggunaan CPU/memori, latensi, dan regresi |
| 15. Kompatibilitas | matriks aplikasi/API/versi/arsitektur, hasil uji aplikasi nyata, serta batasan yang diketahui |
| 16. Mobile | model perangkat spesifik, boot/runtime atau integrasi yang dibedakan jelas, driver dan sensor teruji |
| 17. Pembaruan | tanda tangan, validasi paket, rollback teruji, dan simulasi listrik/ruang penyimpanan gagal |
| 18. Pengujian | workflow terkait lulus pada commit yang tepat, artefak/log disimpan, dan regresi tercakup |
| 19. Distribusi | image/installer dapat diverifikasi checksum-nya dan berhasil dipasang pada target yang dinyatakan |
| 20. Pemeliharaan | prosedur triase, pelacakan regresi, kebijakan rilis, dokumentasi, dan catatan perubahan |

## Urutan pelaksanaan praktis

Peta 20 kelompok tidak berarti semua kelompok dikerjakan berurutan satu per satu. Pelaksanaan dilakukan bertahap dan paralel dengan aturan:
- Fondasi kernel, boot, dan perangkat keras harus mendahului klaim desktop mandiri.
- Kontrak VFS, keamanan, dan package manager harus stabil sebelum memperluas distribusi aplikasi.
- Aplikasi kompatibel baru ditargetkan setelah API/runtime yang diperlukan tersedia dan diuji.
- Integrasi Android host tidak boleh dilaporkan sebagai OS mobile mandiri atau sebagai bukti APK berjalan native.
- Setiap kelompok memiliki satu daftar fase, penanggung jawab kode, tes, artefak, dan hambatan yang dapat ditelusuri.

## Hubungan dengan roadmap resmi

Dokumen ini melengkapi, bukan menggantikan:
- [Roadmap Induk Phase 1–200](ROADMAP-PHASE-001-200.md)
- [Roadmap Phase 51–100](ROADMAP-PHASE-51-100.md)
- [Visi dan Arsitektur Induk](00-visi-dan-arsitektur-induk.md)
- [Rencana Audit Ulang Phase 1–50](RENCANA-AUDIT-ULANG-PHASE-1-50.md)
- [Matriks Kompatibilitas](MATRIKS-KOMPATIBILITAS.md)

Jika nomor, nama, atau dependensi fase berubah, perbarui dokumen ini bersama roadmap sumber dalam PR yang sama. Jangan mengubah status fase tanpa bukti yang dapat direproduksi.
