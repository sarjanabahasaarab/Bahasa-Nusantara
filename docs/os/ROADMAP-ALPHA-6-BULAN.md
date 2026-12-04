# Roadmap NUSANTARA OS Alpha — 6 Bulan

> **Status:** rencana eksekusi, bukan klaim fitur selesai  
> **Baseline audit:** 3 Desember 2026  
> **Rentang rencana:** 24 minggu sejak roadmap disetujui  
> **Produk sasaran:** NUSANTARA OS Alpha eksperimental pada target ARM64/QEMU yang dinyatakan secara eksplisit.

Dokumen ini menerjemahkan visi NUSANTARA OS menjadi urutan pekerjaan yang dapat diuji. Enam bulan adalah target perencanaan untuk menghasilkan **Alpha eksperimental**, bukan janji bahwa OS akan siap dipakai sehari-hari, kompatibel dengan semua perangkat, atau setara OS komersial.

## 1. Definisi selesai untuk Alpha

Alpha dapat dinyatakan tercapai hanya jika semua kriteria berikut memiliki bukti source code, CI, dan artefak uji yang dapat diulang:

1. Kernel ARM64 dapat dibangun secara deterministik dan boot di konfigurasi QEMU yang didokumentasikan.
2. Exception, IRQ, syscall, timer, dan context switching memiliki regression test yang lulus.
3. Scheduler multiprocessor berjalan dengan state CPU-local; uji QEMU `-smp 2` membuktikan kedua CPU online dan menjalankan pekerjaan terjadwal.
4. Remote wakeup/IPI diuji end-to-end: producer mengirim notifikasi, owner CPU memprosesnya, task menjadi runnable, task benar-benar berjalan, dan lifecycle task selesai aman.
5. Reclamation task/address space hanya terjadi setelah bukti handoff stack dan deactivation address space yang sah.
6. Minimal satu jalur userland terdokumentasi dapat menjalankan program contoh melalui syscall yang didukung.
7. Setiap kemampuan yang belum berjalan di perangkat fisik diberi label belum diverifikasi; tidak boleh dipasarkan sebagai dukungan hardware.

## 2. Peta 24 minggu

Estimasi mengasumsikan pengembangan aktif konsisten, review cepat, dan CI tersedia. Setiap fase dapat mundur bila ditemukan bug arsitektural.

| Periode | Fokus | Hasil wajib / gerbang |
|---|---|---|
| Minggu 1–2 | Stabilkan baseline dan regresi | PR #297 Phase 123 diperiksa; seluruh kegagalan QEMU yang relevan direproduksi; daftar CI wajib dan bukti baseline dipublikasikan. |
| Minggu 3–6 | Task lifecycle dan post-switch safety | Mekanisme acknowledgement pasca-handoff benar-benar dipanggil dari konteks aman; uji task-to-task dan idle-stack; tidak ada reclaim prematur. |
| Minggu 7–10 | SMP bring-up QEMU | Dua CPU online; per-CPU state terisolasi; scheduler lokal; affinity/ownership dan lock ordering terdokumentasi. |
| Minggu 11–14 | IPI dan remote wakeup end-to-end | IPI dikirim dan diterima pada CPU target; queue ACCEPT/RETRY/DISCARD terintegrasi dengan scheduler; task yang dibangunkan benar-benar dieksekusi. |
| Minggu 15–18 | Memory dan process boundary | Audit page-table/address-space lifetime, mapping/unmapping, fault handling, kernel/user boundary, serta tes negatif akses ilegal. |
| Minggu 19–21 | Storage dan userland minimum | Pilih satu filesystem sederhana/ramfs yang jelas batasnya; program userland contoh berjalan melalui syscall terdokumentasi. |
| Minggu 22–24 | Stabilitas dan Alpha release candidate | CI matrix, boot log, dokumentasi build/run, known limitations, artefak QEMU, dan checklist rilis Alpha. |

## 3. Prioritas teknis dan urutan dependensi

### P0 — Harus selesai sebelum klaim SMP
- Tutup regresi Phase 123 dan periksa Phase 129 regression guard.
- Audit PR #294–#297 berdasarkan status merge aktual dan hasil workflow, bukan ringkasan percakapan.
- Tentukan titik aman acknowledgement pasca-switch. Hook pemilihan frame sebelum ERET **bukan** bukti bahwa CPU telah berjalan di stack pengganti.
- Sediakan bukti yang membedakan task-to-task handoff dari handoff ke idle stack.
- Tegaskan owner CPU untuk semua operasi scheduler-local.

### P1 — Bukti SMP nyata di QEMU
- Boot dengan `-smp 2`; catat identitas CPU dan status online.
- Jalankan workload yang membuktikan kedua CPU benar-benar mengeksekusi task, bukan hanya terdeteksi.
- Kirim IPI ke CPU target dan verifikasi handler, EOI, serta jalur reschedule.
- Uji race: wakeup saat task transisi, task terminal/stale, queue penuh, dan shutdown/quiesce.
- Tidak boleh melakukan context switch langsung di SGI handler.

### P2 — Fondasi OS yang dapat digunakan
- Audit address-space ownership dan lifecycle frame/page.
- Definisikan ABI syscall minimum dan error contract.
- Implementasikan storage awal dengan batasan eksplisit.
- Sediakan program userland kecil sebagai acceptance test.

### P3 — Kualitas rilis
- Reproducible build, CI required checks, artefak boot, dokumentasi troubleshooting.
- Catat arsitektur/perangkat yang diuji dan yang belum diuji.
- Publikasikan daftar keterbatasan dan prosedur pelaporan bug.

## 4. Acceptance gates

| Gate | Syarat lulus | Bukti minimum |
|---|---|---|
| G0 — Baseline | Regressi diketahui dan dapat direproduksi | CI run IDs, log kegagalan, commit SHA |
| G1 — Lifecycle | Tidak ada task direclaim saat stack/address space masih aktif | QEMU test + lifecycle tests |
| G2 — SMP boot | CPU0 dan CPU1 online | Serial log + konfigurasi QEMU |
| G3 — SMP scheduling | Task berjalan pada kedua CPU | CPU-tagged trace/assertions |
| G4 — Remote wakeup | IPI sampai, task runnable dan dieksekusi di owner CPU | End-to-end QEMU test |
| G5 — Userland | Program user mode menyelesaikan alur syscall | Binary/test fixture + serial PASS |
| G6 — Alpha RC | Seluruh gate sebelumnya lulus dan dokumentasi lengkap | CI green + release checklist |

Tidak ada gate yang boleh dinyatakan lulus hanya berdasarkan host unit test, mock, simulasi in-memory, atau keberadaan API.

## 5. Aturan kerja dan manajemen risiko

- Semua pekerjaan dimulai dari branch fitur dan pull request; gunakan draft selama desain atau CI belum stabil.
- Jangan merge ke `main` otomatis. Merge hanya setelah acceptance criteria dan required checks dipenuhi.
- Satu PR idealnya satu perubahan konseptual, dengan tes regresi yang terkait.
- Perubahan scheduler, exception path, memory reclamation, dan interrupt harus disertai analisis race/lifecycle.
- Jika bukti tidak tersedia, tandai **belum diverifikasi**, bukan selesai.
- Jangan mengejar GUI, kompatibilitas aplikasi eksternal, atau klaim dukungan perangkat sebelum G4/G5 stabil.

## 6. Status awal per 3 Desember 2026

- Fondasi ARM64, exception routing, syscall, timer, per-CPU scheduler primitives, IPI mailbox, dan remote-wakeup queue telah memiliki implementasi serta test terkait di repository.
- PR #297 telah merged, tetapi CI pada head-nya tetap gagal di Phase 123/129 dengan `NUSANTARA_PHASE123_FAIL_REAP`; merge bukan bukti lulus.
- Draft PR #304 menambahkan acknowledgement task-to-task dari syscall callback pada replacement task yang sudah berjalan, serta idle acknowledgement generik untuk Phase 123/124. CI PR #304 masih menjadi gerbang validasi.
- Integrasi maintenance umum untuk task yang hanya dipreempt timer tanpa memasuki syscall masih belum tersedia.
- QEMU `-smp 2` end-to-end untuk remote wakeup dan scheduler belum terbukti.
- Storage/userland Alpha minimum perlu dipastikan melalui audit implementasi dan acceptance test sebelum diberi tanggal komitmen.
- Dukungan hardware fisik belum boleh diasumsikan dari hasil QEMU.

## 7. Definition of Done untuk setiap issue

Sebuah pekerjaan dianggap selesai bila:
1. Kode dan tes masuk melalui PR.
2. Tes terkait lulus pada commit head PR yang sama.
3. Log/artefak membuktikan perilaku yang diklaim.
4. Dokumentasi dan known limitations diperbarui.
5. Tidak ada regresi pada gate sebelumnya.

---

**Prinsip utama:** NUSANTARA OS Alpha dinilai dari bukti sistem yang berjalan, bukan jumlah fase, jumlah commit, atau jumlah fitur yang tertulis di roadmap.
