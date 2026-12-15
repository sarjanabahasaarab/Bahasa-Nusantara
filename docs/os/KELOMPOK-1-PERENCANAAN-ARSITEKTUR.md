# Kelompok 1 — Perencanaan dan Arsitektur Induk NUSANTARA OS

> Dokumen kerja Kelompok 1 dari Peta Induk 20 Kelompok. Dokumen ini mengonsolidasikan keputusan arsitektur dan menetapkan pekerjaan yang dapat diverifikasi. Dokumen ini tidak menyatakan kernel, desktop, driver, atau port perangkat sudah selesai.

## 1. Sasaran

Membangun sistem operasi mandiri yang:
- memiliki kernel dan layanan inti NUSANTARA sendiri, bukan menjadikan kernel Linux, Windows, atau XNU sebagai kernel induk;
- mempunyai pengalaman pengguna dan dokumentasi resmi berbahasa Indonesia;
- menargetkan x86-64 terlebih dahulu untuk jalur PC, dengan ARM64 sebagai target terpisah;
- menyediakan API/ABI, SDK, paket aplikasi, model keamanan, dan layanan sistem yang stabil;
- memperluas kompatibilitas ekosistem lain melalui lapisan terpisah yang diuji per aplikasi;
- dapat dibangun, diuji, dipasang, dipulihkan, dan dipelihara dengan bukti yang dapat direproduksi.

## 2. Batas sistem

### Termasuk dalam produk OS
1. Firmware/boot interface dan pemuat kernel.
2. Kernel NUSANTARA: interrupt, memori, proses/thread, scheduler, syscall, IPC, sinkronisasi.
3. HAL dan driver untuk perangkat yang dinyatakan didukung.
4. Layanan ruang pengguna: init, layanan, akun, konfigurasi, berkas, jaringan, pencatatan, keamanan, paket, pembaruan.
5. Sistem grafis: framebuffer/display, compositor, window manager, desktop shell, toolkit.
6. Aplikasi bawaan dan aplikasi asli NUSANTARA.
7. Bahasa pemrograman, compiler, runtime, SDK, debugger, serta alat pembangun.
8. Installer, image distribusi, pemulihan, dokumentasi, pengujian dan proses rilis.

### Di luar batas klaim
- Toolchain yang dijalankan pada Linux/macOS/Windows untuk membangun NUSANTARA tidak berarti NUSANTARA memakai kernel host tersebut.
- Integrasi dengan ponsel Android eksternal bukan bukti NUSANTARA sudah menjadi OS smartphone.
- Membaca ekstensi atau header aplikasi bukan bukti aplikasi kompatibel dapat dijalankan.
- Menampilkan desktop dalam browser, mock, atau simulator bukan bukti desktop native sudah boot pada perangkat.
- QEMU membuktikan target virtual yang diuji, bukan kompatibilitas semua perangkat fisik.

## 3. Model arsitektur berlapis

```
Aplikasi asli NUSANTARA | Aplikasi kompatibilitas terpilih
                         |
          SDK, GUI Toolkit, Runtime, FFI
                         |
       Layanan ruang pengguna dan sistem
 init | akun | berkas | jaringan | grafis | audio
 keamanan | paket | konfigurasi | pembaruan | log
                         |
       Kontrak System Call dan Kernel–Userland ABI
                         |
                 NUSANTARA KERNEL
 proses | thread | scheduler | memori | IPC
 interrupt | sinkronisasi | syscall | keamanan
                         |
            HAL, firmware interface, driver
                         |
             x86-64 / ARM64 / perangkat
```

Lapisan adalah batas tanggung jawab dan kontrak, bukan keharusan bahwa setiap layanan harus menjadi proses terpisah sejak versi pertama. Pemisahan proses ditentukan oleh kebutuhan isolasi, keandalan, dan kinerja yang dapat diuji.

## 4. Keputusan arsitektur yang berlaku

| ID | Keputusan | Alasan dan konsekuensi |
|---|---|---|
| ADR-001 | Kernel dan layanan inti NUSANTARA adalah produk mandiri. | Kernel OS lain tidak menjadi kernel induk. Komponen/standar terbuka boleh digunakan setelah audit lisensi, keamanan, dan pemeliharaan. |
| ADR-002 | x86-64 menjadi jalur validasi PC awal; ARM64 adalah target port tersendiri. | Setiap target memerlukan toolchain, boot protocol, HAL, driver, dan bukti uji sendiri. |
| ADR-003 | Arsitektur memakai batas kernel, HAL/driver, layanan userland, API/ABI, dan aplikasi. | Memudahkan pengujian dan perubahan subsistem tanpa menyamarkan dependensi. |
| ADR-004 | Bahasa Indonesia menjadi bahasa utama antarmuka dan alur kerja resmi. | Nama standar, protokol, instruksi CPU, format dan simbol API eksternal tetap mengikuti spesifikasi aslinya dan dijelaskan dalam Bahasa Indonesia. |
| ADR-005 | Aplikasi asli NUSANTARA adalah jalur utama; kompatibilitas lintas ekosistem dibangun per target. | Setiap ekosistem memerlukan loader, ABI/API, pustaka/runtime, layanan, keamanan, dan uji aplikasi nyata. |
| ADR-006 | Integrasi smartphone eksternal dibedakan dari port OS mobile. | Transfer/kendali perangkat Android bukan bukti kernel NUSANTARA berjalan pada smartphone. |
| ADR-007 | Fitur hanya dapat dinyatakan selesai berdasarkan bukti pada tingkat yang sesuai. | Dokumentasi, mock, tes unit, CI, QEMU, dan perangkat fisik adalah tingkat bukti yang berbeda. |

## 5. Kontrak lintas subsistem yang wajib distandardisasi

| Kontrak | Pemilik teknis | Konsumen | Kriteria stabil |
|---|---|---|---|
| Boot handoff | Boot/firmware | Kernel, diagnostik | versi protokol, peta memori, argumen boot, validasi input |
| HAL dan driver | Kernel/HAL | layanan perangkat | identitas perangkat, resource, lifecycle, error, sinkronisasi |
| Kernel–Userland ABI | Kernel | init, layanan, runtime | nomor syscall, tipe data, calling convention, error, versi |
| VFS dan I/O | Kernel/layanan berkas | file manager, aplikasi, paket | path, descriptor, izin, operasi atomik, error dan persistensi |
| IPC | Kernel/layanan inti | seluruh layanan | identitas endpoint, hak akses, batas ukuran, timeout, lifecycle |
| API layanan | Layanan userland | aplikasi dan SDK | versi, skema data, izin, timeout, kompatibilitas mundur |
| Paket NAS | Package Manager | installer, toko aplikasi, runtime | manifest, identitas, versi, dependensi, tanda tangan, izin, rollback |
| Grafis/input | HAL, compositor, toolkit | desktop dan aplikasi | format buffer, event, fokus, skala, aksesibilitas |
| Konfigurasi | layanan konfigurasi | Pengaturan dan layanan | skema, validasi, persistensi, migrasi versi |
| Pembaruan/pemulihan | layanan update/boot | installer dan sistem | tanda tangan, slot/strategi pemulihan, rollback, audit |

Tidak boleh ada dua definisi berbeda untuk satu kontrak publik. Skema dan nomor versi harus disimpan dalam satu lokasi sumber kebenaran, lalu digunakan oleh implementasi dan tes.

## 6. Aturan dependensi

1. Boot handoff harus tersedia sebelum klaim kernel dapat boot konsisten.
2. Kernel dan ABI dasar harus tersedia sebelum layanan userland bergantung padanya.
3. Memori, interrupt, proses, dan IPC menjadi dependensi untuk layanan yang membutuhkan isolasi.
4. Driver dan HAL harus membuktikan akses perangkat sebelum layanan mengiklankan fitur perangkat.
5. VFS dan model izin harus mendahului file manager, installer, serta aplikasi yang menyimpan data.
6. API grafis dan input harus stabil sebelum toolkit dan desktop mengklaim operasi native.
7. ABI/API serta model keamanan harus stabil sebelum memperluas kompatibilitas aplikasi.
8. Installer, pembaruan, dan pemulihan membutuhkan image yang dapat diverifikasi serta penyimpanan yang telah diuji.

Dependensi boleh dikerjakan paralel hanya jika kontraknya sudah disepakati dan perubahan kontrak dikoordinasikan.

## 7. Matriks target dan bukti

| Target | Tujuan awal | Bukti yang wajib dicatat |
|---|---|---|
| x86-64 QEMU | validasi boot dan integrasi kernel awal | versi QEMU, konfigurasi mesin, image/hash, log serial, exit code, tes |
| PC x86-64 fisik | dukungan perangkat PC yang dinyatakan | model CPU/board/firmware/GPU/storage, konfigurasi, log dan hasil uji |
| ARM64 QEMU | validasi port arsitektur | mesin virtual, firmware, image/hash, log serial dan tes |
| Papan ARM64 fisik | dukungan papan yang dinyatakan | model/versi papan, SoC, firmware, driver, periferal, log dan hasil uji |
| Smartphone fisik | hanya setelah model dan boot chain dipilih | model/SoC, status bootloader, device tree/ACPI, driver, layar, input, daya, radio dan hasil uji |

Status satu target tidak diwariskan ke target lain.

## 8. Peta keterlacakan ke roadmap

Pemetaan ini menghubungkan pekerjaan Kelompok 1 dengan fase sumber. Nomor fase tidak diubah oleh dokumen ini.

| Area arsitektur | Fase terkait | Catatan audit |
|---|---|---|
| Identitas, prinsip, tata kelola, spesifikasi dan dokumentasi | 1–5 | Roadmap historis mencatat fase-fase ini; tetap audit bukti dan tautan sumber saat perubahan dilakukan. |
| Kontrak bahasa/toolchain dan layanan pendukung | 6–42 | Termasuk dalam fondasi historis; bukan semuanya pekerjaan arsitektur kernel. |
| IR, backend, executable, bootstrap kernel | 43–50 | Verifikasi build dan boot target secara terpisah; status historis bukan sertifikasi perangkat. |
| ABI dan stabilisasi kernel | 51–60 | Kontrak ABI, syscall nyata, init, interrupt, scheduler, IPC, memori dan gerbang kernel. |
| HAL dan port multi-arsitektur | 61–70, 91–93 | Menetapkan batas generik dan kode spesifik arsitektur. |
| Desktop dan layanan OS | 71–90 | Bergantung pada kernel, driver, penyimpanan, grafis dan API layanan. |
| Integrasi perangkat dan rilis awal | 94–100 | Harus menyebut target perangkat dan tingkat bukti. |
| Kompatibilitas dan ekosistem lanjutan | 101–150 | Riset/target bertahap; tidak boleh dianggap implementasi tersedia. |
| Hardening, SDK, sertifikasi dan kesiapan rilis | 151–200 | Memerlukan audit keamanan, kompatibilitas, performa, distribusi dan pemeliharaan. |

## 9. Daftar pekerjaan Kelompok 1

| ID | Pekerjaan | Hasil yang harus dihasilkan | Status awal |
|---|---|---|---|
| K1-01 | Inventaris dokumen sumber | daftar dokumen normatif, roadmap, status dan pemilik sumber kebenaran | BERJALAN |
| K1-02 | Catatan keputusan arsitektur | ADR dengan alasan, konsekuensi, status dan riwayat revisi | BERJALAN |
| K1-03 | Spesifikasi kontrak lintas subsistem | skema ABI/API/boot/HAL/VFS/IPC/paket yang berversi | BELUM DIVERIFIKASI |
| K1-04 | Peta dependensi | graf dependensi kernel, layanan, desktop, aplikasi dan distribusi | BERJALAN |
| K1-05 | Matriks target perangkat | target virtual/fisik, konfigurasi dan bukti yang diwajibkan | BELUM DIVERIFIKASI |
| K1-06 | Keterlacakan persyaratan | setiap sasaran produk terhubung ke fase, kode, tes, dan bukti | BELUM DIVERIFIKASI |
| K1-07 | Pemeriksaan konsistensi | validasi tautan, ID ADR, fase, kontrak dan istilah | BELUM DIVERIFIKASI |

Status awal di atas adalah status pekerjaan Kelompok 1 dalam dokumen ini, bukan perubahan status Phase 1–200.

## 10. Gerbang Kelompok 1

Kelompok 1 baru dapat dinyatakan **SELESAI DOKUMENTASI** apabila:
- seluruh dokumen normatif saling merujuk tanpa kontradiksi;
- setiap keputusan arsitektur memiliki ID, alasan, konsekuensi, dan status;
- kontrak publik memiliki satu sumber kebenaran, versi, pemilik dan tes konsumen;
- dependensi utama dan target perangkat dicatat;
- setiap persyaratan produk dapat ditelusuri ke fase dan bukti;
- pemeriksaan tautan/struktur otomatis lulus.

Kelompok 1 baru dapat dinyatakan **TERVALIDASI IMPLEMENTASI** jika kontrak tersebut juga cocok dengan kode nyata, build, tes integrasi, dan bukti QEMU/perangkat yang relevan. Kelulusan dokumentasi saja tidak memenuhi gerbang implementasi.

## 11. Dokumen normatif terkait

- [Konstitusi Produk NUSANTARA OS](KONSTITUSI-PRODUK-NUSANTARA-OS.md)
- [Visi dan Arsitektur Induk](00-visi-dan-arsitektur-induk.md)
- [Roadmap Induk Phase 1–200](ROADMAP-PHASE-001-200.md)
- [Roadmap Phase 51–100](ROADMAP-PHASE-51-100.md)
- [Peta Induk 20 Kelompok Proses](PETA-20-KELOMPOK-PROSES-OS.md)
- [Matriks Kompatibilitas](MATRIKS-KOMPATIBILITAS.md)

Jika keputusan berubah, buat revisi ADR dan perbarui dokumen yang terdampak dalam PR yang sama. Jangan mengubah kontrak publik diam-diam atau menandai target selesai tanpa bukti yang dapat direproduksi.
