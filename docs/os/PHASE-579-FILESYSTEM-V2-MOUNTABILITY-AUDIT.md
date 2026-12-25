# Phase 579 — Audit kelengkapan layout filesystem v2 untuk mount namespace

## Status

Audit arsitektur berbasis kode pada `main` commit `0649185e6d722dcfc98f823257ea436ec6c1e83f`. Dokumen ini tidak mengubah format disk, tidak melakukan I/O, dan bukan persetujuan untuk menjalankan formatter.

## Temuan yang terverifikasi

1. `09-fs-superblock-v2.h` hanya mendeskripsikan lokasi superblock, bitmap, tabel inode, awal area data, root inode, dan feature flags. Tidak ada referensi eksplisit untuk metadata direktori atau journal.
2. `09-fs-format-v2-plan.c` menghitung layout superblock, bitmap, tabel inode, dan data. Planner belum menentukan lokasi/cadangan directory-record region atau journal.
3. `09-directory-record-io.h/.c` menyediakan load/store record direktori, tetapi alamat LBA dan kapasitas region diberikan oleh caller. API mengharuskan caller mencadangkan rentang itu secara eksklusif.
4. `09-filesystem-namespace-io.h/.c` mempersistensikan rename ke region direktori yang caller sediakan. Varian durable menggunakan journal, tetapi alamat dan kapasitas journal juga caller-supplied.
5. `09-fs-mount-v2-format.c` memuat superblock, bitmap, dan tabel inode. Jalur mount ini belum memuat directory records atau memulihkan journal namespace.
6. `09-inode-v2.c` saat ini hanya menerima extent-map reference untuk inode bertipe regular file; directory inode tidak dapat menunjuk extent map melalui kontrak tersebut.

## Dampak

Dengan kontrak saat ini, planner v2 dapat menghasilkan geometri metadata dasar dan mount dapat memvalidasi superblock/bitmap/inode table, tetapi belum ada satu sumber kebenaran on-disk yang mengikat root directory records dan journal ke layout partisi. Karena itu, membuat formatter yang menulis hanya layout planner saat ini belum cukup untuk menghasilkan filesystem v2 yang memuat namespace persisten secara deterministik.

## Gerbang sebelum formatter destruktif

- Tetapkan satu kontrak on-disk untuk direktori: directory data yang extent-backed dengan aturan inode/extent berversi, atau metadata directory table yang direferensikan eksplisit oleh superblock versi baru.
- Tetapkan lokasi, kapasitas, versi, dan kebijakan recovery journal. Jangan mengandalkan alamat magic atau caller-supplied yang tidak direkam pada disk.
- Pastikan semua rentang metadata saling eksklusif, berada di dalam partisi, dan ditandai allocated pada bitmap.
- Mount harus memvalidasi dan memuat seluruh struktur namespace sebelum mempublikasikan status mounted.
- Formatter wajib punya otorisasi destruktif eksplisit, batas partisi, identitas target, urutan write/flush/readback, serta uji kegagalan parsial dan recovery.
- Pertahankan kompatibilitas v2; perubahan semantik layout/inode harus memakai versi atau feature contract yang eksplisit, bukan reinterpretasi diam-diam.

## Rekomendasi implementasi

Jangan menambahkan disk writer dulu. Langkah berikutnya adalah menyepakati skema versi berikutnya untuk direktori dan journal, lalu implementasikan validator/loader read-only serta pengujian geometri dan overlap. Setelah mount read-only dapat memuat root namespace secara konsisten, baru bangun formatter dengan write-order dan recovery.

## Batasan bukti

Audit ini adalah pemeriksaan struktur kode dan API. Ia tidak membuktikan filesystem telah diuji pada perangkat fisik, dan tidak mengubah status kesiapan ISO/installer.
