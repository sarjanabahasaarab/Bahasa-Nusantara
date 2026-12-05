# Baseline Rekayasa Ekosistem NUSANTARA

> **Status:** baseline audit dan rencana kerja, bukan sertifikasi kesiapan produksi.  
> **Tanggal snapshot:** 2 Desember 2026  
> **Branch dasar:** `main`  
> **Commit dasar:** `385f74adc4fe64cb1647398347527084ac0a22b1`

## 1. Tujuan

NUSANTARA dikembangkan sebagai satu ekosistem terpadu: bahasa pemrograman, compiler dan toolchain, runtime dan pustaka, kernel dan layanan sistem operasi, SDK aplikasi, aplikasi bawaan, serta mekanisme distribusi dan pembaruan.

Dokumen ini menetapkan baseline teknis dan urutan validasi lintas lapisan. Dokumen ini tidak menyatakan fitur selesai hanya karena direktori, API, mock, simulator, atau dokumen desain tersedia.

## 2. Peta lapisan dan kontrak integrasi

| Lapisan | Cakupan | Kontrak yang harus dibuktikan |
|---|---|---|
| Bahasa | Lexer, parser, AST, tipe, diagnostik | Spesifikasi sintaks/semantik konsisten dengan perilaku compiler dan interpreter |
| Compiler | NIR/SSA, backend LLVM/AOT, linker | Program sumber menghasilkan artefak deterministik yang dapat dimuat target |
| Runtime & stdlib | Memori, proses, konkurensi, kripto, I/O | API memiliki semantik, batas keamanan, dan perilaku kegagalan yang teruji |
| Kernel | Boot, allocator, interrupt, scheduler, syscall, driver | Invarian memori dan CPU terjaga; boot dan layanan dibuktikan di QEMU serta perangkat yang dinyatakan |
| ABI & system services | ABI user/kernel, syscall, loader, filesystem, networking | Aplikasi userland berkomunikasi melalui kontrak stabil dan validasi input |
| SDK & framework | Web, desktop, mobile, database, game | API mengarah ke runtime/layanan yang benar-benar tersedia pada target; mock diberi label simulasi |
| Aplikasi & distribusi | Aplikasi bawaan, package manager, installer, OTA | Paket dapat dibangun, ditandatangani, diverifikasi, dipasang, diperbarui, dan dipulihkan |
| Developer experience | CLI, IDE, LSP, debugger, dokumentasi | Pengembang dapat membangun, menguji, mendiagnosis, dan mengemas aplikasi secara berulang |

## 3. Baseline bukti pada snapshot

### 3.1 Revisi yang diperiksa

- Commit `main`: `385f74adc4fe64cb1647398347527084ac0a22b1`
- Subjek commit: merge Phase 167 — validasi manifest pemetaan identitas boot ARM64.
- Node.js minimum dalam `package.json`: `>=22.13.0`.
- Skrip validasi utama mencakup lint TypeScript, build, `npm test`, certification gate, CI test, dan quality gate.

### 3.2 Sinyal CI

Pada commit dasar di atas, snapshot Actions yang diperiksa menunjukkan:
- Workflow **Bootable Kernel & QEMU Validation**: berhasil.
- Workflow **Continuous Integration**: gagal.
- Workflow **Continuous Integration & Real QEMU Validation**: berhasil pada pemeriksaan sebelumnya.
- Workflow **ARM64 QEMU Boot (Phase 92)**: gagal pada langkah build image AArch64.
- Beberapa workflow ARM64 lain berhasil; hasil antar-workflow tidak boleh digabung menjadi satu klaim “semua lulus” atau “semua gagal”.

Akar kegagalan CI harus diambil dari log job dan direproduksi sebelum perubahan kode dibuat. Ringkasan status workflow saja tidak cukup untuk menyimpulkan akar masalah.

### 3.3 Tata kelola dan keamanan

- Pemeriksaan branch `main` pada snapshot mengembalikan `protected: false`; required checks dan aturan proteksi belum diberlakukan pada branch tersebut.
- Akses integrasi audit tidak memiliki hak administrasi untuk mengubah aturan repository.
- Status Private Vulnerability Reporting, Dependabot alerts, secret scanning, dan push protection belum dapat dipastikan melalui audit ini.
- Kebijakan keamanan repositori telah meminta pelaporan privat dan melarang publikasi detail eksploitasi di issue publik.
- Temuan keamanan harus ditangani secara privat dan tidak dicantumkan sebagai detail eksploitasi dalam dokumen publik.

### 3.4 Konsistensi dokumentasi pengujian

README utama dan `pengujian/README.md` tidak konsisten dalam menyebut jumlah langkah pemeriksaan terintegrasi (51 versus 52). Hitung ulang harus didasarkan pada perintah aktual di `package.json` dan workflow CI. Jangan memperbarui badge atau klaim jumlah sebelum inventaris tersebut direkonsiliasi.

## 4. Risiko lintas ekosistem yang perlu ditangani

| Risiko | Dampak | Bukti yang diperlukan sebelum ditutup |
|---|---|---|
| CI agregat gagal | Perubahan lintas modul tidak memiliki sinyal integrasi yang tepercaya | Log per job, reproduksi lokal/runner, akar masalah, dan rerun hijau |
| Branch protection tidak aktif | `main` dapat menerima perubahan tanpa required checks | Required status checks dan kebijakan review diaktifkan oleh admin |
| Klaim fitur melampaui bukti | Pengguna mengira simulasi sama dengan implementasi target | Matriks status implementasi, simulator, QEMU, dan perangkat nyata |
| Kontrak antar-lapisan belum teruji end-to-end | Modul lulus sendiri-sendiri tetapi gagal saat dipakai bersama | Skenario source-to-binary-to-runtime-to-OS yang dapat diulang |
| Status SMP/ARM64 belum dibuktikan penuh | Risiko race, konteks CPU, interrupt, dan kepemilikan task | Uji multi-CPU QEMU, stress, dan perangkat ARM64 target |
| Metrik pengujian tidak sinkron | Badge dan laporan kualitas menyesatkan | Generator metrik atau satu sumber angka yang diuji otomatis |

## 5. Urutan kerja yang disarankan

### Tahap A — Stabilkan sistem pengembangan
1. Dapatkan log dan reproduksi semua kegagalan workflow CI pada commit yang sama.
2. Perbaiki kegagalan satu per satu; jangan menutupi job gagal dengan menghapus atau melemahkan tes.
3. Rekonsiliasi jumlah suite dan kasus uji dari sumber konfigurasi aktual.
4. Minta pemilik dengan hak admin mengaktifkan branch protection dan required checks untuk `main`.

**Kriteria keluar:** lint, build, test, quality gate, dan certification gate memiliki hasil yang dapat ditelusuri pada commit yang sama.

### Tahap B — Kunci kontrak bahasa dan toolchain
1. Tetapkan contoh program kanonis dan hasil yang diharapkan untuk lexer, parser, type checker, interpreter, NIR, backend, dan linker.
2. Tambahkan uji kesetaraan semantik interpreter versus hasil kompilasi pada subset bahasa yang dinyatakan.
3. Tetapkan format artefak, ABI, versi runtime, dan kompatibilitas paket.

**Kriteria keluar:** contoh program yang sama memiliki perilaku setara pada jalur eksekusi yang didukung, atau perbedaannya didokumentasikan sebagai batasan.

### Tahap C — Kematangan kernel dan userland
1. Prioritaskan invarian boot, peta memori, allocator, exception, syscall, dan isolasi proses.
2. Bedakan pengujian host, QEMU, dan perangkat fisik.
3. Jangan menyatakan SMP, driver, atau dukungan arsitektur siap sebelum tes target membuktikannya.

**Kriteria keluar:** boot, memori, interrupt, syscall, dan userland lolos skenario integrasi per arsitektur yang dinyatakan.

### Tahap D — Integrasi SDK dan aplikasi
1. Petakan setiap API framework ke layanan runtime/OS yang menjadi dependensinya.
2. Tandai backend mock/simulasi secara eksplisit.
3. Bangun satu aplikasi contoh end-to-end per target sebelum memperluas katalog fitur.

**Kriteria keluar:** aplikasi contoh dibangun, dijalankan, diuji, dikemas, dan didistribusikan pada target yang dinyatakan.

### Tahap E — Distribusi dan kesiapan pengguna
1. Verifikasi integritas paket, signature, provenance, dan reproducible build.
2. Uji instalasi, upgrade, rollback, serta pemulihan.
3. Jalankan uji perangkat nyata dan dokumentasikan daftar perangkat yang benar-benar didukung.

**Kriteria keluar:** jalur rilis dapat diulang dan bukti kompatibilitas dapat diaudit.

## 6. Quality gate minimum untuk setiap perubahan

- [ ] Perubahan berada di branch selain `main`.
- [ ] Ruang lingkup dan kontrak yang berubah dijelaskan.
- [ ] Tes regresi untuk perilaku baru atau bug ditambahkan.
- [ ] Lint/typecheck dan build lulus.
- [ ] Tes modul terkait lulus.
- [ ] Tes integrasi lintas-lapisan terkait lulus.
- [ ] Tidak ada rahasia, kredensial, atau artefak lokal yang ikut dikomit.
- [ ] Status simulasi, QEMU, dan perangkat nyata dibedakan.
- [ ] CI pada commit PR selesai dan hasilnya ditinjau.
- [ ] Merge hanya dilakukan setelah review dan seluruh required checks terpenuhi.

## 7. Batas audit ini

Dokumen ini merangkum metadata GitHub, konfigurasi, dan dokumen repositori yang diperiksa pada snapshot di atas. Ini bukan audit keamanan formal, bukan verifikasi seluruh source code, bukan hasil menjalankan seluruh tes secara lokal, dan bukan sertifikasi perangkat keras. Setiap temuan harus diperbarui setelah log, kode, dan hasil eksekusi yang lebih lengkap tersedia.

## 8. Referensi internal

- `README.md`
- `ROADMAP.md`
- `docs/os/00-visi-dan-arsitektur-induk.md`
- `docs/os/ROADMAP-PHASE-51-100.md`
- `docs/os/arm64/PHASE-174-PERCPU-STATE-ARCHITECTURE.md`
- `pengujian/README.md`
- `.github/workflows/ci.yml`
- `KEAMANAN.md`
