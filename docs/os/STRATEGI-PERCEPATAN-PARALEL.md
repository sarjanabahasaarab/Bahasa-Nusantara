# Strategi Percepatan NUSANTARA OS — Pengembangan Paralel

> **Phase 154 — tata kelola eksekusi dan integrasi paralel**  
> Status: **PROPOSAL IMPLEMENTASI** sampai perubahan ini ditinjau dan digabung. Dokumen ini tidak menyatakan fitur kernel atau OS baru telah selesai.

## 1. Tujuan

Mempercepat tercapainya NUSANTARA OS yang dapat di-boot dan dipasang pada perangkat sasaran dengan mengurangi waktu tunggu antarpekerjaan, menghindari perubahan yang saling bertabrakan, dan memusatkan integrasi pada bukti build serta pengujian.

Strategi ini mempertahankan sasaran produk: kernel dan layanan inti NUSANTARA sendiri, pengalaman pengguna berbahasa Indonesia, serta dukungan x86-64 dan ARM64 secara bertahap. Sistem operasi induk lain boleh dipakai sebagai lingkungan pengembangan, tetapi bukan sebagai kernel NUSANTARA.

## 2. Aturan dasar

1. **Satu sumber kebenaran:** `main` adalah baseline integrasi; pekerjaan dilakukan pada branch terpisah.
2. **Satu PR, satu tujuan teknis:** perubahan kecil dan terukur lebih mudah ditinjau, diuji, dan dibatalkan.
3. **Kontrak sebelum integrasi:** subsistem yang dikerjakan paralel harus menyepakati header/API, format data, kepemilikan memori, error code, dan kriteria penerimaan.
4. **Tidak ada klaim tanpa bukti:** status SELESAI membutuhkan implementasi, pengujian relevan, CI pada commit yang tepat, dan batasan yang dinyatakan.
5. **Tidak melemahkan gerbang:** jangan menonaktifkan tes, mengurangi strictness, atau menandai simulator sebagai pengujian perangkat fisik.
6. **Integrasi rutin:** branch disinkronkan dengan `main` secara berkala; PR kecil digabung setelah seluruh pemeriksaan wajib lulus dan konflik diselesaikan.
7. **Perubahan berisiko tinggi bertahap:** boot, allocator, page table, interrupt, dan scheduler tidak digabung bersamaan tanpa batas antarmuka yang jelas.

## 3. Jalur kerja paralel

| Jalur | Ruang lingkup | Hasil yang harus dibuktikan |
|---|---|---|
| A. Kernel & memori | FDT/UEFI memory map, PMM, VMM, allocator, interrupt, scheduler, syscall | Build freestanding, tes unit/negatif, boot QEMU, log serial dan sentinel |
| B. Boot & image | Boot protocol, linker, ELF, UEFI, ISO, konfigurasi QEMU, installer awal | Image dapat dibangun reproducible, boot berulang, jalur gagal teruji |
| C. Driver & perangkat | HAL, PCI/PCIe, penyimpanan virtual, input, jaringan, timer | Enumerasi perangkat, I/O nyata pada target virtual, timeout/error recovery |
| D. Userland & layanan | init, proses pengguna, syscall client, shell, layanan dasar | Proses pengguna dimulai oleh kernel dan berkomunikasi lewat ABI yang tervalidasi |
| E. Desktop & aplikasi | framebuffer, compositor, window manager, shell grafis, aplikasi bawaan | Demo grafis yang dapat diulang pada target yang dinyatakan |
| F. Mobile & ARM64 | Port ARM64, device tree, board support, antarmuka adaptif, integrasi ponsel | Boot pada target ARM64 tertentu; uji perangkat fisik dilaporkan terpisah |
| G. CI, keamanan & rilis | matriks build, QEMU, sanitasi, fuzzing, provenance, dokumentasi ISO | Bukti CI terikat commit, laporan keamanan, artefak dapat diverifikasi |

Jalur-jalur tersebut **tidak semuanya bebas dependensi**. Jalur userland membutuhkan ABI kernel yang stabil; desktop membutuhkan framebuffer dan input; installer membutuhkan boot dan penyimpanan; dukungan aplikasi kompatibel membutuhkan kernel, loader, ABI, runtime, dan layanan yang memadai. Kerjakan pekerjaan yang tidak saling bergantung secara paralel, lalu integrasikan sesuai urutan dependensi.

## 4. Urutan prioritas percepatan

### Gelombang 1 — dapat boot secara konsisten
- Tutup celah integrasi boot x86-64 dan ARM64 yang sudah memiliki kode.
- Pastikan peta memori firmware/FDT divalidasi dan PMM menerima rentang RAM serta reservasi yang benar.
- Buktikan alokasi dan pelepasan frame melalui tes dan jalur boot QEMU.
- Pastikan kegagalan bootstrap mengembalikan keluaran deterministik dan tidak meninggalkan state lama.

### Gelombang 2 — kernel menjalankan userland
- Stabilkan syscall ABI, context switch, interrupt/timer, dan isolasi memori.
- Mulai proses init dan satu program pengguna minimal.
- Uji bahwa fault program pengguna tidak menjatuhkan kernel.
- Simpan log serial dan sentinel boot sebagai artefak CI.

### Gelombang 3 — perangkat dan penyimpanan
- Prioritaskan perangkat virtual QEMU yang dapat diuji otomatis.
- Tambahkan penyimpanan persisten, sistem berkas awal, input, dan jaringan secara bertahap.
- Catat dukungan per perangkat/driver; jangan menggeneralisasi dari satu model.

### Gelombang 4 — desktop dan installer
- Bangun framebuffer, input, compositor, shell grafis, dan aplikasi inti di atas layanan yang stabil.
- Bangun ISO bootable dan alur instalasi/pemulihan setelah penyimpanan serta boot teruji.
- Uji instalasi pada mesin virtual sebelum perangkat fisik.

### Gelombang 5 — kompatibilitas dan mobile
- Prioritaskan aplikasi asli NUSANTARA terlebih dahulu.
- Evaluasi kompatibilitas Linux/Windows/Android per ABI, loader, runtime, pustaka, dan aplikasi nyata.
- Perlakukan menjalankan APK tanpa emulator sebagai proyek runtime/framework tersendiri; integrasi ponsel eksternal bukan hal yang sama.
- Port perangkat mobile hanya untuk model yang boot chain dan drivernya dapat diakses.

## 5. Protokol branch dan Pull Request

Gunakan pola nama branch:
- `work/kernel-<topik>`
- `work/boot-<topik>`
- `work/driver-<topik>`
- `work/userland-<topik>`
- `work/desktop-<topik>`
- `work/mobile-<topik>`
- `work/ci-security-<topik>`

Setiap PR wajib memuat:
- masalah dan ruang lingkup yang spesifik;
- kontrak/API yang berubah;
- daftar berkas utama;
- tes positif, negatif, dan regresi;
- perintah build/test yang dijalankan;
- tautan run CI untuk head commit PR;
- batasan yang belum diselesaikan.

Hindari dua PR mengubah file inti yang sama secara bersamaan. Jika tidak dapat dihindari, tetapkan satu PR sebagai pemilik file dan PR lain mengirim perubahan setelah kontraknya disepakati.

## 6. Gerbang integrasi wajib

Sebuah PR dapat dipertimbangkan untuk digabung hanya jika:
- build dan pemeriksaan statis yang relevan lulus;
- tes subsistem dan regresi lulus;
- tes negatif memeriksa input rusak, batas ukuran, overflow, dan kegagalan sumber daya yang relevan;
- workflow berjalan pada commit head PR terkini, bukan commit lama;
- artefak dan log dapat ditelusuri ke commit serta workflow run;
- tidak ada klaim perangkat fisik berdasarkan QEMU/simulator.

Untuk perubahan kernel/boot, gerbang minimum juga mencakup build freestanding, validasi ELF/image, boot QEMU, serial sentinel, dan pemeriksaan timeout/fault. Bila runner atau perangkat tidak tersedia, status harus **BELUM DIVERIFIKASI**, bukan SELESAI.

## 7. Ukuran kemajuan

Laporkan kemajuan dengan metrik yang dapat diperiksa:
- jumlah gerbang boot yang lulus pada commit terkini;
- jumlah subsistem yang terhubung ke jalur boot produksi (bukan hanya tes terisolasi);
- jumlah target arsitektur/perangkat yang benar-benar diuji;
- jumlah regresi terbuka dan usia PR;
- waktu dari branch dibuat sampai CI dan integrasi;
- jumlah artefak ISO yang berhasil dibangun dan boot;
- daftar keterbatasan yang masih memblokir Developer Preview.

Nomor fase, jumlah berkas, dan jumlah assertion bukan ukuran tunggal kesiapan OS.

## 8. Keputusan ruang lingkup untuk rilis awal

Prioritas rilis awal adalah **ISO x86-64 yang dapat boot dan dipasang pada target yang didukung**, dengan kernel mandiri, userland minimal, penyimpanan dasar, dan antarmuka awal. ARM64 dikembangkan paralel sejauh toolchain dan target virtual/board tersedia, tetapi tidak boleh menunda bukti boot x86-64 yang menjadi sasaran awal. Kompatibilitas aplikasi lintas ekosistem dan dukungan ponsel luas menjadi tahapan lanjutan, bukan syarat palsu yang diklaim sudah tersedia.

## 9. Status Phase 154

Phase 154 mendefinisikan proses kerja dan gerbang integrasi. Dokumen ini sendiri **bukan** bukti bahwa jalur paralel telah berjalan, bahwa CI lulus, atau bahwa NUSANTARA OS sudah dapat dipasang. Implementasi tiap jalur tetap harus dibuktikan melalui PR dan hasil pengujian masing-masing.
