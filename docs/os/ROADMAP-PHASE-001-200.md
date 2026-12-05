# Roadmap Induk NUSANTARA OS — Phase 1–200

> **Dokumen induk perencanaan terpadu.** Roadmap ini menyatukan riwayat fase 1–50, roadmap OS 51–100 yang sudah ada, dan rencana lanjutan 101–200. Daftar ini adalah peta target, bukan bukti bahwa fase sudah selesai.

## Tujuan produk

Membangun NUSANTARA OS sebagai sistem operasi dengan kernel dan userland NUSANTARA, antarmuka desktop dan mobile, ekosistem aplikasi, dukungan perangkat keras yang terukur, serta image instalasi PC. Android/mobile dikembangkan melalui target dan lapisan perangkat yang sesuai; integrasi dengan Android host tidak boleh disamakan dengan OS mobile mandiri.

## Dokumen sumber dan aturan konsistensi

- [Roadmap historis dan audit Phase 1–50](../../ROADMAP.md)
- [Roadmap teknis Phase 51–100](ROADMAP-PHASE-51-100.md)
- [Rekonsiliasi status Phase 1–50](PHASE-1-50-STATUS-RECONCILIATION-2026-12-05.md)

**Aturan:** deskripsi Phase 1–50 mengikuti katalog fase di `ROADMAP.md`; Phase 51–100 mengikuti roadmap teknis yang sudah ada. Dokumen ini tidak mengganti bukti status fase. Jika ada perubahan arsitektur, perbarui dokumen teknis sumber dan roadmap induk dalam perubahan yang sama.

## Kebijakan bahasa dasar: Bahasa Indonesia

**Bahasa Indonesia adalah bahasa utama antarmuka dan pengalaman pengguna NUSANTARA OS.** Pengguna harus dapat memasang, mengatur, mengoperasikan, mencari bantuan, dan menjalankan perintah sistem dalam Bahasa Indonesia tanpa diwajibkan memahami bahasa Inggris.

Cakupan wajib:
- Antarmuka desktop/mobile, menu, dialog, pengaturan, notifikasi, pesan kesalahan, installer, pemulihan, dokumentasi pengguna dan bantuan bawaan tersedia dalam Bahasa Indonesia sebagai pilihan utama/default.
- NUSANTARA Shell/terminal memakai perintah, nama bantuan, pesan keluaran dan panduan skrip berbahasa Indonesia. Contoh perintah native: `bantuan`, `daftar`, `masuk-direktori`, `salin`, `pindah`, `hapus`, `buat-folder`, `lihat-isi`, `cari`, `jalankan`, `matikan`, dan `mulai-ulang`.
- Sediakan profil perintah bergaya CMD dan PowerShell yang menerima padanan/perintah Bahasa Indonesia, bantuan dan pesan kesalahan Indonesia, serta pemetaan parameter yang konsisten. Ini adalah kompatibilitas perilaku perintah yang dipilih, bukan klaim bahwa seluruh CMD/PowerShell Windows sudah kompatibel atau bahwa executable Windows dapat berjalan langsung.
- Perintah Inggris yang lazim dapat disediakan sebagai alias opsional untuk kompatibilitas, tetapi bukan bahasa utama, bukan prasyarat penggunaan, dan tidak boleh mengganti padanan Indonesia.
- Sintaks internal kernel, ABI, protokol jaringan, format berkas, toolchain dan API pihak ketiga boleh mengikuti standar teknisnya. Nama internal tersebut tidak boleh memaksa pengguna memakai bahasa Inggris pada antarmuka atau perintah sehari-hari.
- Arsitektur lokalisasi memakai katalog terjemahan, fallback Bahasa Indonesia, format lokal Indonesia, Unicode, font dan metode masukan yang sesuai. Bahasa lain dapat ditambahkan sebagai pilihan, tetapi instalasi baru memakai Bahasa Indonesia.

Kriteria penerimaan bahasa:
1. Pengguna dapat menyelesaikan alur instalasi, masuk, pengaturan jaringan, pengelolaan berkas, pemasangan aplikasi, pembaruan dan pemulihan sepenuhnya dalam Bahasa Indonesia.
2. Sesi terminal default memakai bantuan, pesan dan perintah native Bahasa Indonesia.
3. Profil kompatibilitas CMD/PowerShell menerima himpunan perintah Indonesia yang didokumentasikan dan lulus tes kesetaraan hasil.
4. Pengujian otomatis memeriksa tidak ada string Inggris yang belum diterjemahkan pada antarmuka utama; pengecualian istilah teknis, merek, nama API dan konten pengguna dicatat.
5. Uji kegunaan dilakukan dengan pengguna berbahasa Indonesia dan hasilnya disimpan sebagai bukti rilis.

## Bahasa pemrograman aplikasi: Bahasa Indonesia sebagai bahasa utama

**NUSANTARA menyediakan bahasa pemrograman asli berbahasa Indonesia sebagai jalur utama untuk membuat aplikasi.** Tujuannya bukan sekadar menerjemahkan dokumentasi atau mengganti label perintah, melainkan membuat warga Indonesia dapat menulis logika program, antarmuka, mengolah data, mengakses perangkat, menguji, membangun, dan menerbitkan aplikasi dengan kosakata serta struktur bahasa Indonesia.

### Prinsip desain bahasa

- Bahasa Indonesia menjadi sintaks bawaan dan materi pertama pada IDE, templat proyek, dokumentasi, pesan compiler, debugger, contoh kode, serta panduan belajar.
- Kata kunci, deklarasi, tipe data, kontrol alur, fungsi, modul, penanganan galat, konkurensi, dan API tingkat pengguna memiliki padanan Indonesia yang konsisten.
- Compiler, parser, formatter, linter, language server, debugger, dokumentasi API, dan generator proyek harus memahami serta menampilkan sintaks Indonesia secara utuh.
- Pengembang tidak diwajibkan menulis kata kunci bahasa Inggris. Istilah teknis yang memang baku, nama produk, nama pustaka eksternal, URL, protokol, dan identifier dari API pihak ketiga boleh dipertahankan bila diperlukan.
- Bahasa lain dapat diimpor atau dihubungkan melalui FFI, binding, generator, dan alat migrasi. Fitur ini bersifat pilihan untuk interoperabilitas, bukan prasyarat membuat aplikasi NUSANTARA.
- Satu proyek memiliki satu representasi semantik dan format berkas yang jelas. Alias atau mode sintaks alternatif tidak boleh menghasilkan perilaku program yang berbeda.

### Contoh sintaks yang ditargetkan

Contoh berikut adalah rancangan pengalaman bahasa yang harus distandardisasi melalui spesifikasi grammar dan tes compiler; contoh ini bukan klaim bahwa semua fiturnya sudah tersedia pada runtime saat ini.

```nusantara
program HaloDunia

fungsi utama() mulai
    tampilkan("Halo, Indonesia!")
selesai
```

```nusantara
fungsi hitung_luas(panjang: Bilangan, lebar: Bilangan) -> Bilangan mulai
    kembalikan panjang * lebar
selesai

jika hitung_luas(8, 5) > 30 maka
    tampilkan("Luas cukup besar")
selain
    tampilkan("Luas kecil")
akhir
```

```nusantara
tipe Pengguna = rekaman {
    nama: Teks,
    umur: Bilangan
}

fungsi sapa(pengguna: Pengguna) mulai
    tampilkan("Halo, " + pengguna.nama)
selesai
```

Kata kunci dan padanan istilah harus didefinisikan dalam satu glosarium resmi, termasuk sekurangnya: `program`, `fungsi`, `mulai`, `selesai`, `kembalikan`, `jika`, `maka`, `selain`, `akhir`, `selama`, `untuk`, `dalam`, `tipe`, `rekaman`, `gunakan`, `coba`, `tangkap`, `lempar`, `benar`, `salah`, dan `kosong`. Bentuk final wajib ditetapkan di spesifikasi grammar agar tidak berubah-ubah antarversi.

### Jenis aplikasi yang harus dapat dibuat

1. Aplikasi desktop: jendela, menu, formulir, tabel, notifikasi, aksesibilitas dan penyimpanan.
2. Aplikasi mobile: layar sentuh, navigasi, kamera, berkas, sensor, notifikasi dan lifecycle sesuai izin perangkat.
3. Aplikasi web: antarmuka, layanan server, API HTTP, autentikasi dan basis data.
4. Aplikasi sistem: layanan latar, utilitas terminal, pengelola berkas, alat administrasi dan otomasi.
5. Aplikasi pendidikan, bisnis, produktivitas, multimedia, permainan dan perangkat IoT melalui pustaka/SDK yang diuji.

### Alur pengembangan yang harus tersedia

- IDE berbahasa Indonesia dengan editor, pelengkapan kode, penjelasan galat, navigasi simbol, refactor, debugger dan terminal.
- Pembuat proyek terpandu: pengguna memilih jenis aplikasi, nama, target perangkat dan templat; IDE menghasilkan struktur proyek yang dapat dipahami dan diedit.
- Pustaka standar dan SDK UI yang konsisten lintas desktop, mobile dan web, dengan dokumentasi contoh dalam Bahasa Indonesia.
- Perintah pembangunan proyek dalam Bahasa Indonesia, misalnya `buat-proyek`, `jalankan`, `uji`, `bangun`, `kemas`, dan `terbitkan`; opsi Inggris hanya alias kompatibilitas.
- Simulator/emulator untuk pengujian awal, lalu pengujian nyata pada perangkat yang didukung. Hasil simulator tidak boleh dianggap sebagai sertifikasi perangkat fisik.
- Sistem paket, penandatanganan, izin, sandbox, distribusi dan pembaruan terhubung ke Package Manager/App Store NUSANTARA.

### Kompatibilitas dan interoperabilitas

Compiler bahasa Indonesia menggunakan AST/IR dan backend yang sama dengan toolchain NUSANTARA, sehingga kode Indonesia tidak menjadi cabang compiler yang terpisah. Interoperabilitas dengan C, C++, Rust, JavaScript, Python, Java, API Android, web dan ABI sistem dilakukan melalui binding/FFI, generator, atau runtime yang diuji. Ketergantungan eksternal harus dicatat, versi dan lisensinya diperiksa, serta galat lintas bahasa dijelaskan dalam Bahasa Indonesia. Jangan menjanjikan konversi otomatis sempurna untuk semua bahasa atau pustaka.

### Kriteria penerimaan bahasa pemrograman

1. Pemula dapat membuat, menjalankan, menguji dan membangun aplikasi contoh tanpa menulis kata kunci bahasa Inggris.
2. Tes grammar mencakup kata kunci, Unicode, identifier, komentar, string, tipe, fungsi, modul, kontrol alur dan diagnostik.
3. Compiler menghasilkan IR/backend yang sama untuk program ekuivalen dan lulus uji kesetaraan hasil.
4. IDE, formatter, linter, language server dan debugger menampilkan sintaks serta pesan utama dalam Bahasa Indonesia.
5. SDK menyediakan contoh aplikasi desktop, mobile, web dan layanan sistem yang dapat dibangun pada target yang benar-benar didukung.
6. Tutorial berjenjang, glosarium istilah, referensi API dan pesan galat ditinjau oleh penutur/pengajar Indonesia.
7. Paket aplikasi yang dihasilkan melewati pemeriksaan izin, sandbox, tanda tangan dan uji regresi sebelum distribusi.

### Hubungan fase

- Phase 1–20: spesifikasi sintaks Indonesia, lexer/parser, AST, tipe, runtime, pustaka, compiler, formatter, linter dan LSP.
- Phase 21–35: kerangka tes, paket, debugger, IDE, database, web dan layanan aplikasi.
- Phase 36–42: binding GUI/mobile dan API perangkat.
- Phase 43–50: IR, backend native, linker, executable dan batas keamanan proses.
- Phase 76–90: toolkit UI, runtime aplikasi, shell, package manager dan aplikasi inti.
- Phase 101–120: aplikasi bawaan, paket, sandbox, repositori dan App Store.
- Phase 121–130: FFI, runtime dan lapisan kompatibilitas.
- Phase 131–150: SDK mobile serta komunikasi PC–Mobile.
- Phase 181–190: SDK publik, IDE, dokumentasi, simulator, sertifikasi paket dan beta pengembang.
- Phase 191–200: audit kompatibilitas, keamanan, regresi dan kelayakan rilis.

## Peta dependensi antarkelompok

1. **Phase 1–20 — Bahasa dan toolchain:** sintaks, compiler, runtime, pustaka dan perkakas.
2. **Phase 21–30 — Fondasi OS dan layanan:** ABI, syscall, proses, thread, IPC, timer dan layanan.
3. **Phase 31–42 — Memori, keamanan dan mobile framework:** isolasi, akses, GUI/mobile dan integrasi perangkat.
4. **Phase 43–50 — Backend native dan kernel awal:** NIR, LLVM, linker, executable, kernel, boot dan user mode.
5. **Phase 51–60 — Kernel/ABI:** syscall CPU nyata, init, interrupt, scheduler, IPC dan memori.
6. **Phase 61–70 — Firmware/perangkat:** UEFI/ACPI, bus, driver, storage, USB, input dan jaringan awal.
7. **Phase 71–80 — Grafis/desktop:** framebuffer, compositor, window manager, shell dan gerbang Desktop Alpha.
8. **Phase 81–90 — Layanan/aplikasi inti:** akun, init manager, shell, file manager, paket dan OS Preview.
9. **Phase 91–100 — Multi-arsitektur/mobile awal:** ARM64, HAL, adaptasi UI, integrasi smartphone, keamanan dan Developer Preview.
10. **Phase 101–120 — Aplikasi dan distribusi:** aplikasi desktop, paket, sandbox, repositori dan App Store.
11. **Phase 121–130 — Kompatibilitas:** runtime dan compatibility layer dengan matriks aplikasi teruji.
12. **Phase 131–150 — Mobile dan ekosistem:** layanan mobile dan komunikasi PC–Mobile.
13. **Phase 151–160 — Keamanan/pemulihan:** threat model, secure boot, enkripsi, backup dan recovery.
14. **Phase 161–170 — Build/installer:** image reproducible, ISO, instalasi, update dan rollback.
15. **Phase 171–180 — Kualitas:** performa, stress test dan matriks perangkat.
16. **Phase 181–190 — Ekosistem pengembang:** SDK, IDE, portal, repositori dan beta publik.
17. **Phase 191–200 — Finalisasi:** audit keterlacakan, regresi, kandidat rilis dan v1.0.

### Aturan hubungan teknis

- Kernel dan ABI Phase 21–60 menjadi kontrak untuk driver, layanan, desktop, aplikasi dan mobile.
- Driver Phase 61–70 menyediakan perangkat yang dipakai grafis, jaringan, audio, storage dan manajemen daya.
- Desktop Phase 71–80 dan layanan Phase 81–90 dibangun di atas API kernel/userland yang sama.
- Phase 91–100 memperluas arsitektur dan faktor bentuk; tidak boleh mengklaim dukungan perangkat tanpa pengujian.
- Package manager Phase 111–120 menjadi saluran distribusi untuk aplikasi dan pembaruan OS.
- Compatibility layer Phase 121–130 harus dibuktikan per aplikasi/API; format paket saja tidak menjamin aplikasi dapat berjalan.
- Mobile Phase 131–140 dan konektivitas Phase 141–150 memakai protokol, identitas dan kontrol izin yang terdokumentasi.
- Keamanan Phase 151–160 berlaku lintas seluruh komponen, bukan hanya fitur yang dibuat pada kelompok tersebut.
- Installer Phase 161–170 mengemas artefak dari kernel, driver, layanan, desktop dan aplikasi yang telah lulus gerbang.
- Phase 191–200 memverifikasi bukti dari semua fase, bukan membuat ulang komponen.

## Daftar fase 1–50 — fondasi bahasa dan OS

| Phase | Nama fase |
|---:|---|
| 1 | Identitas & Fondasi |
| 2 | Konstitusi Bahasa |
| 3 | Lisensi & Tata Kelola |
| 4 | Spesifikasi Sintaks (EBNF) |
| 5 | Dokumentasi Awal & Panduan |
| 6 | Lexer (Penganalisis Leksikal) |
| 7 | Parser & AST |
| 8 | Interpreter Runtime |
| 9 | Sistem Tipe & Type Checker |
| 10 | Operator & Presedensi 8 Tingkat |
| 11 | Percabangan Kondisional |
| 12 | Perulangan Iteratif |
| 13 | Fungsi & Prosedur Lanjutan |
| 14 | Struktur Data (Daftar & Peta) |
| 15 | Sistem Modul & Ruang Nama |
| 16 | Sistem Paket (Package Manager) |
| 17 | Standard Library (8 Modul) |
| 18 | Sistem Error & Diagnostik |
| 19 | Toolchain, Formatter & Linter |
| 20 | Language Server Protocol (LSP) |
| 21 | Testing Framework & Quality Gate |
| 22 | Package Ecosystem & Local Registry |
| 23 | Build System & Distribusi Desktop |
| 24 | CI/CD & GitHub Actions Workflow |
| 25 | Debugger & Profiler Nusantara |
| 26 | Nusantara IDE Foundation & DevTools |
| 27 | Package Ecosystem & Dependency Graph |
| 28 | Standard Library Expansion |
| 29 | Database API & SQLite Native |
| 30 | Web Application Framework |
| 31 | Authentication, Session & RBAC |
| 32 | Object-Relational Mapping (ORM) |
| 33 | Fullstack Application Generator |
| 34 | Real-time & Background Worker |
| 35 | HTTP Client & External API |
| 36 | GUI & Desktop Application Framework |
| 37 | Mobile Application Framework |
| 38 | Mobile Native Device API Integration |
| 39 | Mobile Networking & Cloud Services |
| 40 | Mobile App Distribution & Packaging |
| 41 | Mobile Store Integration & Release |
| 42 | Mobile App Update & OTA System |
| 43 | Intermediate Representation (NIR) & SSA |
| 44 | LLVM Native Compiler Backend & AOT |
| 45 | Linker & Standalone Executable |
| 46 | High-Performance Concurrency (Actor Model) |
| 47 | Nusantara Game Development Kit (Game SDK) |
| 48 | Nusantara OS: Minimal Kernel Interface |
| 49 | Nusantara OS: Bootable Kernel & Hardware Validation |
| 50 | Nusantara OS: Process Isolation & User Mode |

## Daftar fase 51–100 — kernel, perangkat, desktop dan Developer Preview

| Phase | Target hasil |
|---:|---|
| 51 | Kernel–Userland ABI v1: kontrak ABI, syscall manifest, validasi argumen, versi ABI. Implementasi helper yang sudah ada harus disambungkan ke jalur CPU nyata. |
| 52 | Generalisasi jalur syscall x86-64 yang sudah terbukti pada bootstrap: stub ABI reusable, penyimpanan state per-thread/per-CPU, validasi privilege transition, dispatcher syscall bersama dan copyin/copyout berbasis page table. |
| 53 | Init process dan urutan boot layanan: kernel memulai proses pertama, kegagalan init ditangani secara aman. |
| 54 | Interrupt controller dan timer yang dapat dipilih: PIC/APIC, timer, interrupt routing, pengujian interrupt nyata pada QEMU. |
| 55 | Context switch dan scheduler: pergantian proses/thread nyata, preemption terukur, uji starvation dan fault. |
| 56 | IPC dan sinkronisasi kernel: kanal pesan, mutex/semaphore/event, batas hak akses dan uji deadlock. |
| 57 | Manajemen memori fisik: peta memori firmware, allocator frame, reservasi wilayah kernel/perangkat. |
| 58 | Memori virtual dan isolasi: page permission, guard page, copyin/copyout aman, ASLR bila siap. |
| 59 | Kernel allocator dan diagnostik: heap, deteksi korupsi, stack guard, dump panic dan jejak serial. |
| 60 | Gerbang kernel minimum: boot berulang, proses pengguna, syscall, timer, IPC, memori, dan laporan regresi terintegrasi. |
| 61 | Boot firmware dan konfigurasi perangkat: UEFI memory map, ACPI dasar, tabel perangkat dan validasi input firmware. |
| 62 | Bus dan enumerasi perangkat: PCI/PCIe, identitas vendor/device, resource mapping yang aman. |
| 63 | Kerangka driver dan DMA: lifecycle driver, interrupt, DMA mapping, IOMMU jika perangkat mendukung. |
| 64 | Penyimpanan blok: driver awal untuk perangkat virtual QEMU, antrean I/O, timeout dan error recovery. |
| 65 | Partisi dan sistem berkas persisten: GPT dan implementasi sistem berkas awal dengan pemeriksaan integritas. |
| 66 | USB host dan perangkat input: xHCI bertahap, keyboard dan mouse USB pada target yang didukung. |
| 67 | Input perangkat dan HID: keyboard, pointer, touch abstraction, tata letak papan ketik Indonesia. |
| 68 | Jaringan lapisan dasar: Ethernet, buffer paket, perangkat jaringan virtual, pengujian kehilangan paket. |
| 69 | Protokol jaringan: IPv4/IPv6 bertahap, ARP/NDP, UDP/TCP, DHCP dan DNS dengan pengujian interoperabilitas. |
| 70 | Gerbang perangkat dan penyimpanan: boot dari image, baca/tulis persisten, input fisik/virtual, dan jaringan dasar. |
| 71 | Mode grafis framebuffer melalui firmware/driver yang didukung, mode teks pemulihan tetap tersedia. |
| 72 | Driver tampilan awal dan pengelolaan buffer layar; jangan mengklaim akselerasi GPU sebelum ada driver nyata. |
| 73 | Sistem jendela dan compositor: permukaan, clipping, damage tracking, input routing. |
| 74 | Window manager: jendela, fokus, pemindahan, pengubahan ukuran, workspace. |
| 75 | Desktop shell: panel, menu aplikasi, notifikasi, task switcher dan sesi pengguna. |
| 76 | Toolkit GUI asli: tombol, teks, daftar, formulir, tata letak, aksesibilitas dan tema. |
| 77 | Font, teks dan lokalisasi: Bahasa Indonesia sebagai locale utama, Unicode, font fallback, IME, format tanggal/angka Indonesia dan katalog terjemahan. |
| 78 | Audio framework: perangkat audio target, mixer, layanan audio dan uji latensi dasar. |
| 79 | Pengelola daya: shutdown/reboot, idle, baterai dan suspend/resume sesuai dukungan firmware. |
| 80 | Gerbang Desktop Alpha: boot ke desktop grafis, login/sesi sederhana, input, audio dasar dan pemulihan. |
| 81 | Sistem akun, identitas pengguna, grup, izin dan pengelolaan sesi. |
| 82 | Sistem layanan/init manager, konfigurasi layanan, dependensi dan pencatatan log. |
| 83 | NUSANTARA Shell dan terminal berbahasa Indonesia sebagai default: perintah native Indonesia, bantuan/pesan Indonesia, skrip, pipeline, pekerjaan dan hak akses; alias Inggris hanya opsional. |
| 84 | Pengelola berkas: direktori, salin/pindah, pencarian, metadata dan operasi aman. |
| 85 | Pengaturan sistem: tampilan, input, jaringan, suara, daya, akun dan bahasa. |
| 86 | Pengelola paket: format paket bertanda tangan, dependensi, repositori dan rollback. |
| 87 | Model keamanan aplikasi: sandbox, capability permissions, isolasi proses, audit dan kebijakan. |
| 88 | Runtime dan API aplikasi asli NUSANTARA: ABI stabil, pustaka sistem, layanan GUI dan contoh aplikasi. |
| 89 | Aplikasi produktivitas awal: editor teks, penampil dokumen/gambar, kalkulator dan pengarsip. |
| 90 | Gerbang OS Preview: installer, akun, desktop, shell, berkas, pengaturan, paket dan aplikasi inti. |
| 91 | Kerangka port ARM64: toolchain, ABI, boot protocol dan target QEMU ARM64. |
| 92 | Boot kernel ARM64 dan serial console pada target virtual yang didukung. |
| 93 | HAL lintas arsitektur: pemisahan kode CPU x86-64/ARM64 dari subsistem generik. |
| 94 | Antarmuka adaptif desktop/tablet/telepon; tata letak responsif dan navigasi sentuh. |
| 95 | Integrasi smartphone fisik melalui USB/Wi-Fi: transfer berkas, notifikasi dan kontrol berizin; bukan emulator. |
| 96 | Driver/perangkat seluler awal pada satu papan atau perangkat ARM64 yang terdokumentasi dan dapat diuji. |
| 97 | Instalasi, pemulihan dan pembaruan sistem bertanda tangan dengan rollback aman. |
| 98 | Hardening keamanan: threat model, secure boot design, fuzzing parser/protokol, audit privilege dan respons kerentanan. |
| 99 | Matriks perangkat keras: daftar model/konfigurasi yang benar-benar boot, driver yang bekerja, dan fitur yang belum didukung. |
| 100 | NUSANTARA OS Developer Preview: image bootable, SDK awal, dokumentasi Bahasa Indonesia, laporan uji, daftar keterbatasan dan proses kontribusi. |

## Daftar fase 101–200 — aplikasi, mobile, keamanan dan rilis

| Phase | Target hasil |
|---:|---|
| 101 | Kontrak layanan desktop dan API aplikasi v1 |
| 102 | File manager native: operasi berkas, metadata, pencarian dan pemulihan |
| 103 | Terminal sistem: shell, pipeline, skrip dan izin proses |
| 104 | Editor teks native dengan penyimpanan aman dan pemulihan sesi |
| 105 | Pusat pengaturan: tampilan, input, jaringan, audio, daya dan akun |
| 106 | Pengelola proses dan pemantau sumber daya |
| 107 | Aplikasi kalender dan pengingat lokal |
| 108 | Penampil dokumen, gambar dan media dengan API sistem |
| 109 | Aksesibilitas: pembaca layar, navigasi papan ketik dan skala UI |
| 110 | Gerbang aplikasi desktop: uji integrasi seluruh aplikasi inti |
| 111 | Spesifikasi paket aplikasi dan manifest bertanda tangan |
| 112 | Package manager: instalasi, penghapusan dan verifikasi paket |
| 113 | Dependency resolver dan konflik versi |
| 114 | Repositori paket dan metadata yang dapat diverifikasi |
| 115 | Application launcher dan asosiasi jenis berkas |
| 116 | Sandbox aplikasi berbasis capability |
| 117 | Izin aplikasi dan dialog persetujuan pengguna |
| 118 | Pembaruan aplikasi atomik dan rollback |
| 119 | NUSANTARA App Store: katalog, pencarian dan kanal rilis |
| 120 | Gerbang distribusi aplikasi: tanda tangan, instalasi dan pembaruan |
| 121 | Compatibility framework dan matriks ABI/API, termasuk rancangan profil perintah CMD/PowerShell dengan padanan Bahasa Indonesia |
| 122 | Lapisan kompatibilitas POSIX terbatas untuk aplikasi yang dipilih |
| 123 | Runtime aplikasi web terisolasi |
| 124 | Runtime JavaScript dan integrasi API sistem |
| 125 | Runtime Python dan pustaka yang didukung |
| 126 | Runtime Java/JVM bila toolchain dan lisensi dependensi tersedia |
| 127 | Lapisan kompatibilitas Android berdasarkan API yang teruji |
| 128 | Importer/konverter paket aplikasi dengan validasi keamanan |
| 129 | SDK porting dan panduan adaptasi aplikasi |
| 130 | Gerbang kompatibilitas: uji per aplikasi, versi dan arsitektur |
| 131 | Arsitektur NUSANTARA Mobile dan kontrak layanan bersama |
| 132 | Mobile system service dan lifecycle aplikasi |
| 133 | Native host Android dan jembatan layanan |
| 134 | Activity/window manager untuk perangkat mobile |
| 135 | Input sentuh, gesture dan rotasi layar |
| 136 | Keyboard virtual dan metode masukan Bahasa Indonesia |
| 137 | Status bar, quick settings dan notifikasi mobile |
| 138 | Izin, privasi dan isolasi aplikasi mobile |
| 139 | Penyimpanan mobile, media dan akses berkas berizin |
| 140 | Gerbang mobile: paket, instalasi, lifecycle dan uji perangkat |
| 141 | Protokol aman PC–Mobile dan discovery perangkat |
| 142 | Sinkronisasi berkas dengan konflik dan pemulihan |
| 143 | Sinkronisasi notifikasi lintas perangkat |
| 144 | Clipboard lintas perangkat dengan kontrol privasi |
| 145 | Pairing perangkat melalui jaringan lokal |
| 146 | Transfer data terenkripsi dan autentikasi peer |
| 147 | Identitas dan sesi terpadu lintas perangkat |
| 148 | Sinkronisasi pengaturan dan preferensi pengguna |
| 149 | Remote assistance dengan persetujuan eksplisit |
| 150 | Gerbang ekosistem PC–Mobile dan uji interoperabilitas |
| 151 | Threat model menyeluruh untuk kernel, layanan dan aplikasi |
| 152 | Secure boot dan rantai kepercayaan sesuai platform |
| 153 | Verifikasi integritas kernel, modul dan paket |
| 154 | Manajemen kunci dan penyimpanan rahasia |
| 155 | Enkripsi volume dan perlindungan data pengguna |
| 156 | Hardening sandbox, syscall dan capability |
| 157 | Firewall, privasi jaringan dan kontrol izin |
| 158 | Backup terenkripsi dan pemulihan selektif |
| 159 | Recovery environment dan pemulihan sistem gagal boot |
| 160 | Audit keamanan independen dan penanganan kerentanan |
| 161 | Build reproducible untuk kernel, root filesystem dan image |
| 162 | Pipeline pembuatan ISO BIOS/UEFI sesuai target |
| 163 | Installer PC dengan mode coba dan instalasi |
| 164 | Partisi GPT, filesystem, mount dan validasi disk |
| 165 | Instalasi bootloader dan konfigurasi boot recovery |
| 166 | Deteksi perangkat dan pemilihan driver saat instalasi |
| 167 | Paket instalasi mobile untuk perangkat yang didukung |
| 168 | Pembaruan OS bertanda tangan dan staged rollout |
| 169 | Rollback transaksi pembaruan dan pemulihan kegagalan |
| 170 | Gerbang instalasi: clean install, upgrade, rollback dan recovery |
| 171 | Optimasi waktu boot dan startup layanan |
| 172 | Optimasi penggunaan RAM dan kebocoran memori |
| 173 | Optimasi scheduler, latency dan fairness |
| 174 | Optimasi compositor, rendering dan respons UI |
| 175 | Optimasi konsumsi daya dan baterai |
| 176 | Optimasi filesystem, cache dan I/O |
| 177 | Optimasi jaringan dan kestabilan koneksi |
| 178 | Stress test, fuzzing dan endurance test |
| 179 | Matriks kompatibilitas perangkat keras yang benar-benar diuji |
| 180 | Gerbang stabilitas lintas arsitektur dan perangkat |
| 181 | SDK resmi, template proyek dan API reference |
| 182 | Dokumentasi pengembang Bahasa Indonesia |
| 183 | IDE NUSANTARA dan integrasi toolchain |
| 184 | Debugger sistem dan aplikasi |
| 185 | Simulator perangkat dan lingkungan uji terisolasi |
| 186 | Test harness aplikasi dan sertifikasi paket |
| 187 | Portal pengembang dan panduan kontribusi |
| 188 | Repositori aplikasi publik dan proses kurasi |
| 189 | Pelaporan bug, telemetry opt-in dan proses respons |
| 190 | Beta publik, triase umpan balik dan perbaikan |
| 191 | Audit keterlacakan seluruh Phase 1–190 terhadap kode dan tes |
| 192 | Rekonsiliasi API, ABI, manifest dan dependensi lintas fase |
| 193 | Uji regresi kernel, boot, proses dan memori |
| 194 | Uji regresi driver, storage, jaringan dan daya |
| 195 | Uji desktop, aksesibilitas dan aplikasi inti |
| 196 | Uji Android/mobile dan integrasi PC–Mobile pada perangkat terpilih |
| 197 | Audit keamanan, privasi, lisensi dan rantai pasok |
| 198 | Build kandidat rilis dan pembuatan artefak checksum |
| 199 | Uji instalasi nyata, upgrade, rollback dan dokumentasi rilis |
| 200 | Rilis stabil NUSANTARA OS v1.0 dengan catatan dukungan dan keterbatasan |

## Gerbang penyelesaian wajib setiap fase

| Gerbang | Kriteria |
|---|---|
| G1 — Analisis | Tujuan, dependensi, risiko dan kriteria penerimaan ditulis |
| G2 — Implementasi | Kode terintegrasi; tidak membuat komponen duplikat |
| G3 — Unit test | Pengujian unit relevan lulus |
| G4 — Integrasi | Kontrak API/ABI dan alur lintas komponen diuji |
| G5 — Regresi | Fitur terdahulu tidak rusak |
| G6 — Platform | CI sesuai target arsitektur berhasil |
| G7 — Bukti | Log, artefak, versi toolchain dan commit dicatat |
| G8 — Dokumentasi | Dokumen teknis dan panduan diperbarui |

### Status resmi

- **SELESAI:** semua gerbang wajib untuk ruang lingkup fase terpenuhi dan ada bukti.
- **SEBAGIAN:** implementasi ada, tetapi satu atau lebih gerbang belum terpenuhi.
- **TERTUNDA:** bergantung pada toolchain, perangkat atau fase prasyarat.
- **GAGAL:** tes wajib gagal dan belum diperbaiki.
- **BELUM DIMULAI:** implementasi belum dimulai.

Pengujian mock/simulator, QEMU, emulator mobile, perangkat fisik dan sertifikasi produksi harus dilaporkan terpisah. Kelulusan di satu lingkungan tidak otomatis menyatakan semua target tersertifikasi.

## Proses kerja GitHub yang wajib

1. Sinkronkan branch kerja dari `main` terbaru.
2. Periksa roadmap, source tree, isu dan pull request agar tidak menduplikasi pekerjaan.
3. Pastikan dependensi fase sudah tersedia atau pecah pekerjaan prasyarat terlebih dahulu.
4. Kerjakan satu perubahan logis per branch/PR.
5. Sertakan tes, dokumentasi, kriteria penerimaan dan bukti.
6. Jalankan CI dan tes regresi yang relevan; perbaiki kegagalan sebelum merge.
7. Setelah merge, perbarui status fase di dokumen status resmi.
8. Jangan menandai fase SELESAI hanya karena file atau mock telah dibuat.

## Tonggak produk

| Tonggak | Hasil yang ditargetkan |
|---|---|
| Phase 50 | Fondasi kernel, boot, executable dan user mode yang dapat diuji |
| Phase 80 | Desktop Alpha dengan grafis dan input pada target yang didukung |
| Phase 90 | OS Preview dengan layanan dan aplikasi dasar |
| Phase 100 | Developer Preview multi-arsitektur dengan dokumentasi dan batas dukungan |
| Phase 150 | Ekosistem aplikasi dan integrasi PC–Mobile |
| Phase 170 | ISO/installer, pembaruan dan rollback yang teruji |
| Phase 190 | Beta publik dan ekosistem pengembang |
| Phase 200 | Kandidat rilis tervalidasi dan NUSANTARA OS v1.0 |

## Catatan rilis dan batas klaim

Roadmap ini tidak menjanjikan semua perangkat PC/Android atau seluruh aplikasi dari sistem lain akan langsung kompatibel. Dukungan harus dicantumkan dalam matriks perangkat dan aplikasi yang diuji. Target "OS mandiri" berarti kernel, userland, layanan dan pengalaman NUSANTARA dikembangkan sebagai produk sendiri; penggunaan toolchain, firmware interface, protokol standar atau driver pihak ketiga harus diungkapkan secara teknis dan sesuai lisensi.
