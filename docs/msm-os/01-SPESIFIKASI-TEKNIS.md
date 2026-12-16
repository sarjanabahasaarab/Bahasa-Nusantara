# Spesifikasi Teknis Awal MSM OS

- **Versi:** 0.1.0
- **Status:** rancangan teknis yang menjadi dasar audit dan implementasi bertahap
- **Acuan konstitusi:** [00-KONSTITUSI-MSM-OS.md](00-KONSTITUSI-MSM-OS.md)

## 1. Sasaran rilis

### Sasaran pertama: MSM OS x86-64 Development Image

Image pengembangan pertama harus dapat:
1. Dibangun ulang dari source pada runner bersih.
2. Menghasilkan kernel ELF yang valid dan dapat diperiksa.
3. Di-boot melalui jalur firmware/bootloader yang didokumentasikan.
4. Menulis log serial dengan penanda boot yang deterministik.
5. Menginisialisasi memori dan interrupt minimum secara aman.
6. Menangani kegagalan fatal tanpa hang yang tidak terdiagnosis.
7. Menjalankan uji QEMU otomatis dengan batas waktu dan kode keluar yang jelas.

Sasaran pertama **bukan** desktop lengkap, dukungan semua PC, atau ISO produksi.

## 2. Arsitektur logis

```
Aplikasi MSM dan aplikasi kompatibel
        |
SDK, API, kerangka antarmuka, MSM Visual
        |
Layanan ruang pengguna: init, berkas, jaringan,
akun, grafis, audio, paket, pembaruan
        |
ABI kernel-pengguna / panggilan sistem
        |
Kernel MSM OS
        |
HAL, driver, interrupt, DMA, pengelola perangkat
        |
x86-64 PC (sasaran awal) / ARM64 (tahap berikutnya)
```

## 3. Kernel

Kernel awal menggunakan rancangan modular dengan batas yang jelas:
- Boot dan penerimaan informasi firmware.
- Pengelolaan memori fisik dan virtual.
- Tabel deskriptor, pengecualian, interrupt, dan timer.
- Penjadwal, thread, proses, dan pergantian konteks.
- Panggilan sistem dan validasi pointer ruang pengguna.
- IPC dan sinkronisasi.
- Kerangka driver dan enumerasi perangkat.
- Sistem berkas virtual dan penyimpanan.
- Diagnostik, log, panic, dan dump keadaan.

**Aturan integrasi:** sebelum membuat modul baru, audit apakah fungsi serupa sudah ada pada tree. Jangan membuat entry syscall, allocator, scheduler, atau parser boot kedua jika sudah ada implementasi yang harus diperbaiki atau digeneralisasi.

## 4. Boot dan format biner

- Target awal: x86-64 long mode.
- Jalur boot harus menyatakan apakah menggunakan UEFI, Multiboot2, atau protokol lain; jangan mencampur kontrak boot tanpa adapter dan tes.
- Kernel harus freestanding dan tidak bergantung pada libc/runtime host saat berjalan.
- Validasi ELF header, program header, alignment, entry point, alamat virtual/fisik, ukuran, dan checksum sebelum boot.
- Artefak boot harus dihasilkan dari source pada workflow yang sama; artefak lama hanya bukti historis.
- QEMU harus dijalankan dengan konfigurasi mesin, firmware, memori, CPU, dan perangkat yang disimpan sebagai artefak.

## 5. Bahasa MSM

Rangkaian implementasi:
1. Spesifikasi leksikal dan tata bahasa formal.
2. Lexer Unicode dengan posisi sumber yang akurat.
3. Parser dan AST.
4. Pemeriksaan nama dan tipe.
5. Diagnostik Bahasa Indonesia yang stabil dan dapat diuji.
6. Interpreter referensi untuk memvalidasi semantik.
7. Representasi perantara yang terdokumentasi.
8. Backend native x86-64, kemudian ARM64.
9. Linker/format executable dan runtime yang sesuai.
10. Pustaka standar, debugger, formatter, language server, dan pengelola paket.

Contoh sintaks berikut hanya ilustrasi, bukan grammar normatif:

```msm
program Halo

mulai
    tampilkan("Halo dari MSM OS")
selesai
```

Grammar normatif hanya boleh ditetapkan setelah konflik dengan bahasa NUSANTARA yang sudah ada diperiksa. Bahasa MSM tidak boleh mengubah makna program lama secara diam-diam.

## 6. Antarmuka dan MSM Visual

- Toolkit UI native dengan komponen tombol, teks, masukan, daftar, menu, dialog, tabel, gambar, dan tata letak.
- Model aksesibilitas, fokus papan ketik, navigasi sentuh, skala tampilan, dan tema.
- MSM Visual menyimpan definisi proyek dalam format teks/terbuka yang dapat dikendalikan versi.
- Editor visual menghasilkan sumber Bahasa MSM atau representasi proyek yang dapat dibangun secara deterministik.
- Tidak boleh ada proyek yang hanya dapat dibuka atau dibangun oleh layanan proprietari.

## 7. Sistem berkas dan paket

- Spesifikasi VFS, identitas berkas, izin, mount, transaksi, pemulihan, dan integritas.
- Format paket native harus memiliki manifest, versi, arsitektur, dependensi, hash, tanda tangan, izin, dan kebijakan pembaruan.
- Instalasi dan pembaruan harus atomik atau memiliki mekanisme pemulihan yang teruji.
- Paket tidak boleh mengeksekusi skrip pemasangan dengan hak istimewa tanpa kebijakan dan persetujuan yang jelas.

## 8. Keamanan minimum

- Pemisahan kernel dan ruang pengguna.
- Validasi semua batas kepercayaan: pointer, ukuran, indeks, struktur firmware, paket, dan input sistem berkas.
- Tidak menggunakan generator acak non-kriptografis untuk kunci, token, atau rahasia.
- Verifikasi tanda tangan dan hash artefak rilis.
- Prinsip hak minimum, capability/permission, dan isolasi proses.
- Penanganan kegagalan tertutup untuk operasi keamanan.
- Audit dependensi dan lisensi sebelum pembaruan.
- Jangan menyimpan rahasia, token, atau kunci privat di repositori.

## 9. Matriks arsitektur dan perangkat

| Tahap | Target | Bukti wajib |
|---|---|---|
| A | x86-64 QEMU | build bersih, ELF, boot serial, tes kernel |
| B | PC/laptop x86-64 terpilih | model perangkat, firmware, driver, log uji fisik |
| C | ARM64 QEMU dan papan pengembangan | image native, device tree/firmware, boot dan tes |
| D | Tablet ARM64 terpilih | layar sentuh, rotasi, daya, Wi-Fi, audio, penyimpanan |
| E | Telepon pintar terpilih | boot chain, modem, sensor, kamera, telepon, daya, keamanan |

## 10. Kompatibilitas

Kompatibilitas dikembangkan sebagai subsistem terpisah:
- Windows: PE/COFF loader, ABI, API dan layanan yang diperlukan.
- Linux: ELF/ABI dan pemetaan syscall/API terpilih.
- Android: runtime aplikasi, format DEX/APK, layanan dan API yang diperlukan.
- macOS: format Mach-O, ABI/API terpilih, dengan kajian lisensi dan batasan platform.

Setiap tahap harus memiliki matriks aplikasi nyata. Menjalankan aplikasi melalui mesin virtual penuh tidak boleh dilaporkan sebagai kompatibilitas native.

## 11. Gerbang penerimaan

Sebuah fase hanya dapat ditandai selesai jika:
- Implementasi sumber ada dan ditinjau.
- Pengujian positif dan negatif tersedia.
- Uji regresi terkait lulus.
- Build bersih berhasil.
- Bukti QEMU/perangkat sesuai klaim tersedia.
- Dokumentasi dan matriks status diperbarui.
- Tidak ada rahasia atau pelanggaran lisensi yang ditemukan.
- Pull Request disetujui sesuai tata kelola.

## 12. Prioritas implementasi awal

1. Inventaris dan audit seluruh kernel, boot, compiler, runtime, CI, dan artefak yang ada.
2. Rekonsiliasi status implementasi dengan workflow pada commit terkini.
3. Pilih satu jalur boot x86-64 yang benar-benar dipakai; dokumentasikan dan uji.
4. Bangun ulang kernel dari source dan jalankan QEMU dengan bukti log.
5. Tutup bug penghambat pada jalur boot/kernel yang ada sebelum menambah fitur.
6. Generalisasi ABI syscall, memori, scheduler, dan proses berdasarkan audit.
7. Setelah gerbang x86-64 stabil, porting dan verifikasi ARM64.
