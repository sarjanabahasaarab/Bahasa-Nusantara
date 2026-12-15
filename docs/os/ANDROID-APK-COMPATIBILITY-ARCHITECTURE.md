# Arsitektur Kompatibilitas APK Android untuk NUSANTARA OS

> Status: **RANCANGAN TEKNIS — BELUM DIIMPLEMENTASIKAN**
>
> Dokumen ini menetapkan batas dan urutan kerja untuk sasaran menjalankan aplikasi Android pihak ketiga secara langsung pada NUSANTARA OS. Dokumen ini bukan bukti bahwa APK sudah dapat dipasang atau dijalankan.

## 1. Keputusan arsitektur

1. **Kernel tetap kernel NUSANTARA.** Dukungan APK tidak boleh mengganti kernel dengan Linux/Android, memuat kernel Android sebagai jalan pintas, atau mengklaim kompatibilitas hanya karena berkas APK dapat dibaca.
2. **Pisahkan pemasangan dari eksekusi.** Package Manager memverifikasi dan memasang paket; Android Compatibility Runtime menyediakan lingkungan eksekusi dan layanan API. Keberhasilan salah satu tidak membuktikan yang lain.
3. **Prioritaskan ARM64 lebih dahulu**, karena perangkat Android fisik modern umumnya memakai ABI `arm64-v8a`. `x86_64` menjadi target emulator/CI. Dukungan ABI lain harus ditambahkan setelah ada perangkat dan tes yang nyata.
4. **Gunakan kompatibilitas bertingkat dan per aplikasi.** Tidak ada janji semua aplikasi Android berjalan. Setiap klaim harus menyebut versi aplikasi, Android API level yang dipetakan, ABI, fitur yang diuji, dan perangkat.
5. **Fail closed.** Paket rusak, tanda tangan tidak valid, skema tidak didukung, izin berbahaya, atau dependensi yang tidak tersedia harus ditolak dengan alasan yang dapat dipahami pengguna.

## 2. Batas tiga produk yang tidak boleh dicampur

| Jalur | Sasaran | Bukan berarti |
|---|---|---|
| Distribusi mobile Phase 40 | Membangun APK/AAB native untuk aplikasi NUSANTARA yang berjalan di Android | NUSANTARA OS dapat menjalankan APK pihak ketiga |
| Package Manager NUSANTARA Phase 111–120 | Memasang paket aplikasi native NUSANTARA, memverifikasi tanda tangan, izin, dependensi dan rollback | Otomatis memahami Android APK |
| Android compatibility Phase 127 | Memasang dan menjalankan subset aplikasi Android melalui runtime dan layanan kompatibilitas | APK berjalan langsung pada kernel tanpa runtime Android |

Implementasi `APKBuilder` di `src/mobile/distribution/android/` membangun aplikasi Android NUSANTARA melalui Gradle. Itu adalah jalur *build untuk Android host*, bukan Android runtime untuk kernel NUSANTARA. CI emulator Android juga hanya membuktikan aplikasi berjalan pada Android Emulator, bukan pada NUSANTARA OS.

## 3. Struktur subsistem

```text
APK / split APK set
       |
       v
APK Intake (sumber, ukuran, hash, format)
       |
       v
APK Verifier
  - ZIP bounds / CRC / path safety
  - AndroidManifest binary XML
  - DEX header & version
  - signer certificates / APK Signature Schemes
  - ABI, SDK, split & dependency metadata
       |
       v
Compatibility Policy + Permission Review
       |
       +----> Unsupported / unsafe -> reject with Indonesian diagnostic
       |
       v
Package Manager (transactional install / update / rollback)
       |
       v
Per-app sandbox + capability broker
       |
       v
Android Compatibility Runtime
  - ART / DEX execution
  - Bionic-compatible libc and linker
  - JNI bridge
  - Android framework API services
  - Binder-compatible IPC/service model
  - graphics, input, audio, storage, network bridges
       |
       v
NUSANTARA userland services and NUSANTARA kernel ABI
```

### 3.1 APK Intake dan verifier

Verifier harus memeriksa tanpa mengeksekusi konten paket:

- ZIP local headers, central directory, entry count, ukuran terkompresi/tidak terkompresi, rasio kompresi dan batas total.
- Path entry: tolak path absolut, `..`, separator ambigu, duplikasi nama setelah normalisasi, symlink escape, dan nama yang bertabrakan secara case-folding pada filesystem yang tidak case-sensitive.
- CRC hanya untuk mendeteksi kerusakan arsip; **CRC bukan bukti autentisitas**.
- AndroidManifest binary XML: batas ukuran, kedalaman, jumlah string/resource reference, dan parser yang tahan input adversarial.
- DEX: magic/version, ukuran file/header, endian tag, tabel/string/type/proto/method/class offsets, map list, checksum dan batas indeks. Validasi struktur tidak sama dengan verifikasi bytecode aman.
- Native libraries: ELF class, endianness, machine/ABI, segment bounds, relocation policy dan dependensi.
- Resource table dan split metadata: tolak kombinasi split yang tidak lengkap atau saling bertentangan.
- Batas waktu dan memori parser; kegagalan selalu berakhir tanpa perubahan pada sistem.

Jangan mengekstrak seluruh ZIP ke direktori sementara sebelum semua path dan ukuran tervalidasi. Gunakan staging terisolasi, kuota disk, file descriptor relatif ke direktori yang sudah dibuka, dan operasi atomik.

### 3.2 Verifikasi tanda tangan

- Validasi skema APK Signature Scheme v1/v2/v3/v4 sesuai profil yang didukung.
- Gunakan implementasi verifikasi yang teruji dan kompatibel dengan format Android; jangan menulis kriptografi ad hoc.
- Simpan identitas signer dan riwayat signer yang sah untuk setiap package ID.
- Update dengan package ID sama wajib memenuhi aturan kesinambungan signer/rotation yang didukung; signer berbeda ditolak, kecuali ada mekanisme migrasi yang eksplisit dan disetujui pengguna.
- Jangan menganggap APK yang unsigned atau hanya memiliki metadata internal sebagai paket tepercaya.
- Catat SHA-256 artefak dan fingerprint sertifikat. Jangan pernah menyimpan password keystore dalam manifest, log atau source.

### 3.3 Package Manager dan transaksi

Pemasangan aplikasi Android harus berupa transaksi:

1. Baca dan verifikasi paket di staging.
2. Resolusi base APK dan seluruh split wajib.
3. Validasi package ID, versionCode, min/target SDK, ABI, signer dan dependensi.
4. Tampilkan penerbit, sumber, signer fingerprint, izin yang diminta dan peringatan kompatibilitas dalam Bahasa Indonesia.
5. Buat identitas aplikasi dan sandbox dengan capability minimum.
6. Siapkan berkas serta metadata dalam direktori versi baru yang tidak aktif.
7. Commit atomik setelah seluruh validasi berhasil.
8. Perbarui indeks launcher dan asosiasi berkas.
9. Pada kegagalan, hapus staging dan pertahankan versi sebelumnya.

Uninstall juga harus transaksional: hentikan proses, cabut capability, lepaskan asosiasi, lalu hapus data hanya sesuai pilihan pengguna dan kebijakan retensi yang dijelaskan.

### 3.4 Runtime Android

APK berisi DEX, resource, manifest dan kemungkinan native library; file APK bukan executable mandiri. Untuk menjalankan aplikasi secara langsung diperlukan setidaknya:

- ART atau runtime DEX yang kompatibel, termasuk garbage collection, class loading, verifier, JIT/AOT policy, exception, threading dan JNI.
- Bionic-compatible libc/linker untuk native library Android; glibc atau musl tidak dapat dianggap drop-in replacement.
- Android Framework API yang dipetakan ke layanan NUSANTARA.
- Binder-compatible IPC dan model lifecycle komponen (Activity, Service, BroadcastReceiver, ContentProvider).
- Model permission, UID/app identity, storage scoping dan sandbox yang setara atau lebih ketat.
- Bridge grafis, input sentuh/keyboard, audio, kamera, sensor, lokasi, jaringan, notifikasi dan media.
- Pengelolaan proses, alarm, background execution, power policy dan pembatasan resource.

Layanan Android yang memerlukan kernel driver, SELinux behavior tertentu, Google Mobile Services, Play Integrity, DRM/Widevine, anti-cheat, vendor HAL proprietary atau API privat dapat tidak didukung. Hal ini harus ditampilkan sebagai batasan per aplikasi, bukan dilewati dengan menonaktifkan keamanan.

## 4. Model keamanan

| Ancaman | Mitigasi wajib |
|---|---|
| ZIP bomb / decompression bomb | Batas entry, ukuran hasil ekstrak, rasio, waktu dan kuota |
| Zip Slip / symlink escape | Normalisasi path, larangan traversal, staging terikat direktori |
| APK tampering | Verifikasi signature dan hash sebelum instalasi |
| Package takeover | Identitas package + signer continuity |
| Permission abuse | Capability minimum, persetujuan terperinci, revocation |
| App escape | Isolasi address space, syscall allowlist, IPC broker dan uji negatif |
| Dependency confusion | Sumber paket, signer, versi dan provenance yang dapat diverifikasi |
| Downgrade / replay | Kebijakan versionCode, anti-rollback dan metadata transaksi |
| Parser exploit | Parser memory-safe bila memungkinkan, fuzzing dan batas sumber daya |
| Data leakage | Penyimpanan privat per aplikasi, enkripsi sesuai threat model dan audit akses |

Tidak boleh ada opsi instalasi yang mematikan verifikasi signature atau sandbox secara global. Mode pengembang, bila kelak disediakan, harus opt-in, terlihat jelas, terbatas pada paket/sesi tertentu dan tetap mencatat audit.

## 5. Kompatibilitas bertingkat

Gunakan tingkat kompatibilitas pada matriks `docs/os/MATRIKS-KOMPATIBILITAS.md` dan terapkan per profil Android:

- **A0 — Tidak dikenali:** format/arsitektur tidak didukung; ditolak aman.
- **A1 — Paket tervalidasi:** APK/manifest/DEX/signature berhasil diperiksa; belum dapat dieksekusi.
- **A2 — Terpasang:** package transaction, signer continuity dan sandbox lulus; aplikasi belum tentu mulai.
- **A3 — Runtime dasar:** proses DEX mulai, lifecycle dasar dan API inti berfungsi.
- **A4 — Aplikasi terpilih:** aplikasi nyata lulus skenario fungsional yang dipublikasikan.
- **A5 — Profil luas:** katalog aplikasi/versi yang diumumkan lulus regresi berulang pada perangkat target.

Setiap hasil wajib menyebut model perangkat/mesin virtual, kernel commit, ABI, Android API profile, package version, signer fingerprint, fitur diuji, log dan keterbatasan.

## 6. Urutan implementasi yang disarankan

| Tahap | Hasil kerja | Gerbang penerimaan |
|---|---|---|
| P0 — Inventaris | Audit Package Manager NUSANTARA, VFS, process/capability, ELF loader dan service IPC yang benar-benar tersedia | Peta dependensi kode; tidak membuat subsistem duplikat |
| P1 — Paket native NUSANTARA (Phase 111–120) | Manifest, signer, resolver, transactional install, sandbox, permission dan rollback | Paket native NUSANTARA terpasang/dihapus dan diuji di QEMU |
| P2 — APK verifier (bagian Phase 127–128) | ZIP, binary XML, DEX metadata, signer, split dan ELF parser read-only | Corpus valid/invalid + fuzzing; tidak ada eksekusi kode |
| P3 — Isolasi dan package bridge | Package ID, signer database, sandbox, capability dan storage mapping | Uji penolakan paket berbahaya serta rollback |
| P4 — Runtime proof-of-concept | Port/adapter ART, Bionic, JNI dan satu subset framework | Jalankan program DEX minimal di target NUSANTARA; bukan Android Emulator |
| P5 — API dasar | Activity lifecycle, file, network, graphics/input dan IPC subset | Aplikasi demonstrasi nyata lulus di QEMU/perangkat yang dinyatakan |
| P6 — Port aplikasi terpilih | Profil API/ABI dan daftar aplikasi uji | Uji fungsional dan regresi per versi |
| P7 — Sertifikasi | Fuzzing, audit keamanan, performa, baterai, lisensi dan perangkat fisik | Bukti reproduksibel; daftar batasan publik |

**Keputusan urutan:** jangan mulai dengan menyalin ART/Bionic atau membuat APK launcher sebelum P0/P1. Package Manager native dan model capability adalah prasyarat keamanan. P2 boleh dikerjakan sebagai parser terisolasi setelah inventaris P0, tetapi parser tidak boleh menjalankan DEX.

## 7. Suite pengujian wajib

### Paket dan parser
- APK valid, rusak, terpotong, ZIP64, duplikasi entry, path traversal, symlink, ZIP bomb, ukuran overflow dan CRC mismatch.
- Manifest binary XML valid, malformed, nested-depth berlebihan, string pool invalid dan resource reference di luar batas.
- DEX versi yang didukung, offset overflow, map list tumpang tindih, indeks invalid, checksum mismatch dan file kosong.
- Signature valid/tampered, signer berubah, rotation valid/tidak valid, unsigned dan skema yang belum didukung.
- Split APK lengkap/tidak lengkap, ABI mismatch, minSdk terlalu tinggi dan konflik package ID.

### Transaksi dan keamanan
- Instalasi baru, update valid, update signer berbeda, downgrade, uninstall, ruang disk habis, crash sebelum commit dan rollback.
- Permission ditolak, dicabut, dan diberikan ulang; aplikasi tidak boleh mempertahankan akses setelah revocation.
- Aplikasi tidak dapat membaca data aplikasi lain, kernel memory, atau capability yang tidak diberikan.
- Fuzzing parser dan uji resource exhaustion harus berjalan pada CI dengan batas waktu.

### Eksekusi
- Jalankan program DEX minimal pada runtime NUSANTARA, bukan Android Emulator.
- Uji lifecycle, JNI, threading, file, IPC, network, graphics/input dan API level yang dinyatakan.
- Catat hasil QEMU secara terpisah dari perangkat fisik.

## 8. Hubungan dengan roadmap dan dokumen lain

- Phase 111–120: Package Manager dan distribusi aplikasi native NUSANTARA.
- Phase 121: Compatibility framework dan matriks ABI/API.
- Phase 127: Android compatibility layer.
- Phase 128: Importer/konverter paket.
- Phase 129–130: SDK porting dan gerbang uji per aplikasi.
- Phase 131–140: arsitektur mobile NUSANTARA; bukan bukti otomatis runtime Android.
- [Matriks Kompatibilitas](MATRIKS-KOMPATIBILITAS.md) tetap menjadi sumber klasifikasi bukti.
- [Visi dan Arsitektur Induk](00-visi-dan-arsitektur-induk.md) tetap menjadi sumber batas kernel dan strategi runtime.
- [Roadmap Phase 1–200](ROADMAP-PHASE-001-200.md) tetap menjadi urutan fase resmi.

## 9. Status awal yang jujur

| Kemampuan | Status pada saat dokumen dibuat |
|---|---|
| Build aplikasi NUSANTARA menjadi APK/AAB untuk Android host | Implementasi Gradle native tersedia; verifikasi mengikuti workflow mobile |
| Memasang APK pada Android host/emulator | Workflow Android menguji jalur ini; bukan NUSANTARA OS |
| Membaca/verifikasi APK pihak ketiga pada NUSANTARA OS | Belum dibuktikan oleh dokumen ini |
| Package Manager native NUSANTARA lengkap | Target Phase 111–120; harus diaudit dan diuji terhadap source terbaru |
| Menjalankan DEX/ART pada kernel NUSANTARA | Belum dibuktikan |
| Menjalankan aplikasi Android pihak ketiga secara langsung tanpa emulator | Belum didukung/terverifikasi |

**Larangan klaim:** jangan menyatakan “APK Android sudah didukung NUSANTARA OS” sampai setidaknya instalasi, runtime DEX, layanan API dasar, sandbox, dan aplikasi nyata lulus pada NUSANTARA OS itu sendiri.
