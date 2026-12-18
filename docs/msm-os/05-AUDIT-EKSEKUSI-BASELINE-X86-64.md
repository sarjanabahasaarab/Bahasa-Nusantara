# Audit Eksekusi Baseline Kernel x86-64 — MSM OS

- **Tanggal snapshot:** 18 Desember 2026
- **Repositori:** `sarjanabahasaarab/Bahasa-Nusantara`
- **Cabang dasar:** `main`
- **Commit yang diperiksa:** `816b6b1e1ae53cb661f4ec1fde3bcf39e754ab49`
- **Issue pelacakan:** [#966 — audit eksekusi baseline kernel native x86-64](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/issues/966)
- **Status:** audit dokumentasi bukti CI awal; audit source-to-image dan perangkat fisik masih terbuka.

## 1. Bukti CI pada commit baseline

Workflow [NUSANTARA OS — Continuous Integration & Real QEMU Validation #50009193366](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/50009193366) berstatus **completed / success**. Job yang lulus:

| Pemeriksaan | Hasil |
|---|---|
| Pemeriksaan statis dan analisis tipe | LULUS |
| Unit test dan kompilator inti | LULUS |
| NIR, LLVM backend, native linker | LULUS |
| Kernel minimal Phase 48 | LULUS |
| Bootable kernel / Multiboot2 Phase 49 | LULUS |
| Isolasi proses / user mode Phase 50 | LULUS |
| Build ELF dan pembangkitan ISO bootable | LULUS |
| Eksekusi QEMU headless dan validasi 19 sentinel | LULUS |

Workflow [Bootable Kernel & QEMU Validation #50009193272](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/50009193272) mencatat kontrak toolchain, ABI, dan QEMU virt AArch64 **LULUS**. Job QEMU x86-64 di workflow ini masih berjalan pada saat snapshot; hasilnya tidak dianggap selesai.

Workflow [Redis WebSocket Integration #50009193311](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/50009193311) selesai dengan status **success**.

## 2. Pemeriksaan yang masih berjalan pada snapshot

Workflow CI utama [#50009193255](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/50009193255):
- pemeriksaan statis: LULUS;
- clean install: BERJALAN;
- suite otomatis Ubuntu: BERJALAN;
- suite otomatis Windows: BERJALAN;
- suite otomatis macOS Intel: BERJALAN.

Workflow [Mobile Native Validation #50009193285](https://github.com/sarjanabahasaarab/Bahasa-Nusantara/actions/runs/50009193285):
- build APK/AAB Android: langkah build selesai;
- boot emulator, instalasi, dan peluncuran APK: BERJALAN;
- regresi mobile Phase 37–42: belum dimulai pada snapshot;
- validasi iOS: masih dalam antrean.

Ini adalah status saat pengambilan data, bukan hasil akhir workflow.

## 3. Batas klaim

Bukti QEMU menunjukkan artefak kernel/ELF/ISO dari workflow terkait melewati validasi dan boot virtual yang ditentukan. Bukti tersebut tidak otomatis membuktikan:
- semua modul TypeScript di `src/runtime/os/` telah dikompilasi dan ditautkan ke kernel freestanding;
- dukungan semua perangkat keras PC/laptop;
- driver produksi GPU, USB, Wi-Fi, audio, atau perangkat seluler;
- scheduler preemptive, SMP end-to-end, atau perpindahan konteks umum;
- installer yang siap dipakai pada PC fisik;
- kesiapan penggunaan sebagai OS harian.

CI Linux/Windows/macOS membuktikan toolchain berjalan pada runner tersebut, bukan bahwa kernel MSM OS berjalan di atas kernel atau perangkat keras sistem operasi host.

## 4. Klasifikasi arsitektur yang harus dipertahankan

Dokumen audit Phase 1–50 yang sudah ada mencatat empat kategori yang tidak boleh dicampur:
1. **Model OS TypeScript** — logika layanan/runtime yang berjalan di atas host TypeScript/Node.
2. **Generator biner** — encoder x86-64, pembangun ELF, dan pembangkit artefak boot.
3. **Kode native yang masuk ELF** — instruksi/segmen yang benar-benar dihasilkan dan ditautkan ke image.
4. **Layanan yang benar-benar berjalan** — kode yang dibuktikan berjalan pada Ring 0 atau Ring 3 melalui QEMU/perangkat.

Jalur syscall bootstrap x86-64 yang tercatat dalam audit sebelumnya mengatur MSR `IA32_EFER.SCE`, `IA32_STAR`, `IA32_LSTAR`, dan `IA32_FMASK`, masuk melalui `syscall_entry`, serta kembali dengan `SYSRETQ`. Pengujian tersebut membuktikan skenario terbatas, bukan dispatcher ABI umum. State stack syscall yang global, proses yang dijalankan berurutan, dan validasi buffer terbatas masih menjadi batasan yang tercatat.

## 5. Daftar kerja lanjutan — belum dinyatakan selesai

| Area | Status pada laporan ini | Bukti yang masih diperlukan |
|---|---|---|
| Jalur build ELF/ISO dan QEMU | LULUS pada workflow khusus | Reproduksi clean-run dan tautkan log/artefak spesifik |
| Source-to-image trace | BELUM DIVERIFIKASI | Peta entry point, linker script, generator, ELF segment, dan sumber tiap byte image |
| Pemisahan model TS dan kode freestanding | SEBAGIAN TERDOKUMENTASI | Inventaris per modul dan bukti linkage |
| Syscall hardware bootstrap | TERUJI QEMU, skenario terbatas | Pengujian register lengkap, validasi pointer umum, state per-CPU/per-thread |
| Scheduler dan context switch umum | BELUM DIVERIFIKASI | Uji preemption, pergantian thread, penyimpanan/pemulihan konteks |
| Memory map dan MMU ARM64 | BELUM LENGKAP menurut catatan proyek | Pemetaan kernel/user/stack/metadata dan uji QEMU/perangkat |
| Driver dan perangkat fisik | BELUM DIVERIFIKASI | Matriks perangkat, model/revisi, firmware, driver, log |
| Installer PC | BELUM DIVERIFIKASI | Uji instalasi pada disk virtual dan perangkat fisik non-destruktif |
| Audit dependensi, lisensi, secret, provenance | BELUM DIVERIFIKASI oleh snapshot ini | SBOM, pemindaian, provenance, dan hasil review |

## 6. Langkah eksekusi berikutnya

1. Telusuri entry point x86-64, linker script, Multiboot2/UEFI, generator, ELF program headers, dan proses pembentukan ISO.
2. Cocokkan setiap file sumber dengan simbol/segmen ELF dan bukti disassembly; tandai sumber yang hanya model TypeScript.
3. Ambil log lengkap job QEMU dan checksum artefak dari workflow yang selesai.
4. Jalankan ulang workflow yang masih aktif sampai kesimpulan final tersedia.
5. Buat tes terisolasi untuk syscall, register preservation, pointer validation, scheduler, dan context switch sebelum mengubah implementasi.
6. Perbaiki satu akar masalah per PR; jangan lakukan refactor massal atau mengubah status fase tanpa bukti.

## 7. Keputusan status

Laporan ini **tidak menyatakan Phase 1–50 selesai**, tidak menyatakan MSM OS siap instalasi, dan tidak menyatakan dukungan perangkat fisik. Hasil yang dapat diklaim saat snapshot hanya hasil job CI yang secara eksplisit berstatus sukses di atas. Issue #966 tetap terbuka sampai seluruh checklist audit dan kriteria buktinya terpenuhi.
