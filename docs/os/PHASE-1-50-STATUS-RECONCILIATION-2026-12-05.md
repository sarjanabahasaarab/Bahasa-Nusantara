# Rekonsiliasi Status Audit Phase 1–50 NUSANTARA

- **Tanggal pemeriksaan:** 5 Desember 2026
- **Branch dasar:** `main`
- **Commit yang diperiksa:** `069db12e7476f0f7c4329ea6959af63b50d7fd40`
- **Repositori:** `sarjanabahasaarab/Bahasa-Nusantara`
- **Tujuan:** menyelaraskan laporan audit lama dengan kondisi source tree dan bukti GitHub Actions terbaru yang tersedia.

## Keputusan audit saat pemeriksaan

**Status keseluruhan: IMPLEMENTASI TERSEDIA, REVALIDASI CI TERKINI MASIH BERJALAN.**

Jangan mengubah seluruh Phase 1–50 menjadi `PASS` atau `SELESAI TERSERTIFIKASI` hanya karena file sudah ada. Status implementasi, hasil pengujian, simulasi, QEMU, dan sertifikasi perangkat fisik adalah hal berbeda.

## Temuan yang sudah dikonfirmasi

**Manifest CI:** pada snapshot awal `main` (commit `069db12`) ditemukan koma ilegal di `package.json`, yang menyebabkan `npm ci` gagal pada run `47450655728`. Pada `main` yang lebih baru, `package.json` dan `package-lock.json` sudah valid serta versi dependency root cocok. Workflow ARM64 Phase 92 pada run **`47452443554`** berhasil melewati `npm ci`, typecheck, build image AArch64, dan boot QEMU virt + sentinel.

1. Temuan laporan 23 November 2026 bahwa sembilan modul `src/build/*` dan `pengujian/build/uji_build_distribusi_fase23.ts` hilang **sudah tidak berlaku pada commit yang diperiksa**. Kesepuluh path tersebut ada di tree `main`.
2. `package.json` masih mendaftarkan suite Phase 1–50, termasuk fase 23, 43–50. Keberadaan skrip belum membuktikan eksekusinya lulus.
3. Run GitHub Actions `45089555103` pada commit `048834e2a4ca9f0df6753061cea776996afff807` berstatus **success**. Job Phase 48, Phase 49, Phase 50, build ELF/ISO, dan QEMU headless + validasi 18 sentinel semuanya sukses pada run tersebut.
4. Run tersebut merupakan bukti historis pada commit November, bukan bukti bahwa commit `main` tanggal 5 Desember sudah lulus regresi yang sama.
5. Pada commit yang sedang diperiksa, workflow berikut telah terpicu tetapi belum selesai saat audit:
   - CI utama: run `47450655518`
   - Bootable Kernel & QEMU: run `47450655673`
   - OS CI & Real QEMU: run `47450655558`
   - ARM64 Port Foundation: run `47450655507`
6. Workflow ARM64 QEMU Phase 92 run `47450655728` gagal pada langkah **Install dependencies**. Tahap typecheck, build image, dan boot QEMU dilewati. Ini bukan kegagalan Phase 1–50, tetapi menunjukkan masalah dependensi CI di branch utama yang perlu ditangani terpisah.
7. Beberapa artefak `artifacts/phase50/*` di tree masih berisi snapshot lama yang menyatakan ISO belum dibangun dan QEMU belum dijalankan. Pernyataan itu bertentangan dengan bukti CI run `45089555103`; artefak dan laporan harus dibuat ulang/diunggah dari run yang benar, bukan dianggap sebagai bukti terbaru.

## Perbaikan kode tambahan pada branch sinkronisasi

- CSPRNG autentikasi dan mobile secure storage tidak lagi memakai `Math.random()`; jika CSPRNG tidak tersedia, operasi gagal tertutup.
- Fallback pseudo-Scrypt yang bukan algoritma Scrypt dihapus. Hash password kini menolak platform tanpa Scrypt native; dukungan browser memerlukan backend Scrypt WASM/native yang diaudit.
- PKCE menggunakan byte acak kriptografis dan `code_challenge = BASE64URL(SHA-256(code_verifier))`, bukan nilai acak pengganti hash.
- Fixture Phase 48 diperbaiki agar descriptor proses B dibuka dengan mode `rw` sebelum diuji untuk membaca data setelah cleanup proses A.
- Prioritas thread idle kernel diturunkan, agar proses siap tidak mengalami starvation. Pengujian capability menempatkan konteks kernel aktif sebelum memasukkan proses pengguna ke ready queue.
- `ProcessManager` pada `main` terbaru memiliki metode syscall/capability tambahan tetapi kehilangan import tipe. Branch sinkronisasi memulihkan import `ProcessCapabilityRegistry`, `ProcessCapability`, dan `SyscallContext`.

## Matriks status sementara Phase 1–50

**Pemeriksaan statis tambahan pada branch perbaikan:** seluruh **100 skrip pengujian** yang terdaftar di `package.json` mempunyai berkas target yang ditemukan di tree repositori (0 path pengujian hilang). Pemeriksaan ini memvalidasi keberadaan file, bukan hasil eksekusi test. Root dependency pada `package-lock.json` cocok dengan `package.json`.

| Fase | Status pemeriksaan 5 Desember | Bukti dan tindakan berikutnya |
|---|---|---|
| 1–5 | **PASS historis; revalidasi menunggu CI terbaru** | Pemeriksaan fondasi dan skrip fase tersedia; jalankan ulang pada commit terkini. |
| 6–15 | **PASS historis; revalidasi menunggu CI terbaru** | Suite lexer, parser, interpreter, tipe, operator, kontrol alur, fungsi, struktur data, dan modul perlu dikonfirmasi ulang oleh CI terkini. |
| 16–22 | **KODE TERSEDIA; RETEST WAJIB** | Modul package/build sekarang tersedia; status FAIL dari laporan lama tidak boleh dipakai tanpa menjalankan ulang suite. |
| 23 | **KODE TERSEDIA; RETEST + SERTIFIKASI MATRIKS** | Modul build dan suite Phase 23 sudah kembali di tree. Bukti CI 6 target yang tercatat pada laporan 24 November perlu dicocokkan dengan commit terkini. |
| 24–27 | **KODE TERSEDIA; RETEST WAJIB** | CI/CD, debugger, IDE, dan dependency graph harus diuji ulang setelah pemulihan modul build. |
| 28–31 | **PASS HISTORIS; REVALIDASI MENUNGGU CI TERKINI** | Laporan sebelumnya mencatat suite standar library, database, web, dan autentikasi lulus. |
| 32–35 | **RETEST WAJIB** | Status FAIL lama untuk ORM, generator, realtime terkait import build yang hilang; modul sudah tersedia sekarang. HTTP pernah lulus. Semua harus dijalankan ulang. |
| 36 | **PARTIAL** | Suite framework GUI dan job GUI CI perlu bukti pada commit terkini; sesi layar/perangkat fisik tidak otomatis tersertifikasi. |
| 37–42 | **IMPLEMENTASI LULUS DI CI/SIMULATOR; SERTIFIKASI FISIK PARTIAL** | Laporan CI terdahulu mencatat Android Emulator dan iOS Simulator/build lulus. Perangkat fisik, sensor, signing produksi, store, dan OTA produksi tetap belum tersertifikasi. |
| 43 | **RETEST WAJIB** | Suite NIR perlu dijalankan ulang; kegagalan lama berkaitan dengan import modul build yang sekarang ada. |
| 44 | **PARTIAL / TOOLCHAIN DEPENDENT** | Validasi IR pernah lulus; kompilasi native memerlukan LLVM/Clang/LLD pada runner. |
| 45–47 | **RETEST WAJIB** | Linker, actor, dan game SDK perlu pengujian ulang setelah modul build tersedia; klaim lulus belum diberikan tanpa log terbaru. |
| 48 | **PASS PADA QEMU/CI HISTORIS; HARDWARE FISIK BELUM TERSERTIFIKASI** | Run `45089555103`: job Phase 48 sukses. Ulangi di commit terbaru. |
| 49 | **PASS PADA QEMU/CI HISTORIS; HARDWARE FISIK BELUM TERSERTIFIKASI** | Run `45089555103`: job Phase 49 dan boot QEMU sukses. Artefak snapshot lama perlu disinkronkan. |
| 50 | **PASS PADA QEMU/CI HISTORIS; HARDWARE FISIK BELUM TERSERTIFIKASI** | Run `45089555103`: job Phase 50, build ELF/ISO, dan 18 sentinel QEMU sukses. Artefak snapshot lama perlu disinkronkan. |

## Penghambat dan perbaikan yang harus dituntaskan

### P0 — Regresi seluruh toolchain

- Perbaikan awal sudah diterapkan pada branch audit: koma ilegal pada `package.json` dihapus; JSON dan konsistensi root lockfile telah diverifikasi secara statis.
- Perbaikan `npm ci` sudah diverifikasi lulus pada run `47451415655` (Phase 92 ARM64 QEMU).
- Tunggu hasil run CI terkini `47450655518`.
- Pastikan `npm ci`, `npm run lint`, `npm run build`, dan seluruh `npm test` berjalan pada commit yang sama.
- Jika gagal, perbaiki akar masalah di source/package/workflow, bukan menghapus atau melewati suite.
- Cocokkan daftar skrip di `package.json` dengan berkas pengujian yang benar-benar ada.

### P1 — Konsistensi laporan dan artefak

- Ganti laporan lama bertanggal 23 November dengan matriks ini sebagai status rekonsiliasi terbaru.
- Perbarui artefak Phase 49/50 hanya dari build/QEMU aktual. Jangan mengubah teks status menjadi PASS secara manual.
- Pastikan checksum dibuat setelah seluruh artefak final dihasilkan dan diverifikasi ulang.
- Selaraskan README, ROADMAP, laporan fase, dan badge CI agar tidak menampilkan angka/status yang berbeda.

### P2 — Sertifikasi platform dan perangkat

- Linux/Windows/macOS CI hanya membuktikan job yang benar-benar berjalan pada runner tersebut.
- QEMU membuktikan image yang diuji pada mesin virtual, bukan seluruh perangkat PC.
- Android/iOS Emulator bukan pengganti pengujian perangkat fisik.
- Uji hardware fisik harus memiliki model perangkat, firmware, langkah reproduksi, log, dan hasil.

## Kriteria penutupan Phase 1–50

Phase 1–50 baru boleh diberi status **SELESAI TERVALIDASI DI CI** setelah seluruh workflow wajib pada commit terkini selesai dengan `conclusion=success`, tidak ada suite yang dilewati diam-diam, artefak dan checksum konsisten, dan hasil QEMU Phase 49–50 dapat ditelusuri ke run/commit yang sama.

Label **SERTIFIKASI PERANGKAT FISIK** tetap terpisah dan hanya dapat ditutup setelah pengujian hardware nyata dilakukan. Ketiadaan uji fisik tidak boleh disembunyikan dengan status PASS.

## Referensi bukti GitHub

- CI historis Phase 48–50 dan QEMU: https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/45089555103
- CI utama pada commit yang diaudit: https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/47450655518
- QEMU kernel pada commit yang diaudit: https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/47450655673
- OS CI + QEMU pada commit yang diaudit: https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/47450655558
- ARM64 Phase 92 (gagal pada install dependencies): https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/47450655728
