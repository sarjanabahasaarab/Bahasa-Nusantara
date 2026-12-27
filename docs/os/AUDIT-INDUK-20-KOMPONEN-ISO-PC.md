# Audit Induk 20 Komponen ISO PC NUSANTARA OS

> Status dokumen: baseline audit dan gerbang penerimaan. Dokumen ini bukan sertifikasi kesiapan rilis. Status harus diperbarui hanya berdasarkan kode yang ada, hasil CI yang tertaut, dan pengujian perangkat fisik yang dapat diulang.

## Tujuan

Menghasilkan ISO NUSANTARA OS x86_64 yang dapat boot pada PC, dipasang secara permanen ke SSD/HDD, melakukan boot mandiri setelah instalasi, mengenali perangkat yang didukung, serta menyediakan pengalaman desktop yang dapat digunakan.

NUSANTARA OS tetap merupakan OS mandiri. Adapter host untuk pengembangan tidak boleh disamakan dengan driver native atau dijadikan bukti bahwa rilis native telah siap.

## Aturan status

- **RANCANGAN** — baru berupa spesifikasi atau rencana.
- **IMPLEMENTASI PARSIAL** — sebagian kode tersedia, tetapi jalur ujung-ke-ujung belum terbukti.
- **TERUJI OTOMATIS** — pengujian kode/CI lulus; belum otomatis berarti berjalan pada PC fisik.
- **TERUJI QEMU** — perilaku boot/perangkat virtual lulus pada konfigurasi QEMU yang dicatat.
- **TERUJI FISIK** — diuji pada model PC dan perangkat keras yang dicatat.
- **SIAP RILIS** — seluruh kriteria penerimaan komponen lulus, regresi lulus, dokumentasi dan pemulihan tersedia.

Tidak ada komponen yang boleh diberi status SIAP RILIS hanya karena berkas atau antarmuka UI sudah dibuat.

## Inventaris 20 komponen

| No. | Komponen | Cakupan penerimaan minimum | Bukti/area repository yang diketahui | Status baseline |
|---:|---|---|---|---|
| 1 | Bootloader dan boot chain | BIOS/UEFI yang dinyatakan didukung; boot berulang; konfigurasi pemulihan | `docs/os/PHASE-520-PC-ISO-RELEASE.md`, `docs/os/bootloader.md`, build ISO dan sentinel boot | TERUJI QEMU untuk jalur tertentu; perlu matriks firmware/PC |
| 2 | Kernel mandiri | Kernel native boot, panic/diagnostik, kontrak kernel-userland | `src/`, fase kernel 1–60 dan sesudahnya | IMPLEMENTASI PARSIAL; validasi per target |
| 3 | Manajemen memori | allocator fisik/virtual, proteksi halaman, isolasi, OOM dan stress test | `docs/os/memory-validation.md`, fase memori/kernel | TERUJI OTOMATIS/QEMU pada cakupan tertentu; belum sertifikasi penuh |
| 4 | Proses, thread, scheduler dan CPU | lifecycle, context switch, preemption, syscall dan isolasi proses | fase kernel/ABI, ProcessManager dan syscall | IMPLEMENTASI PARSIAL; butuh gerbang integrasi kernel |
| 5 | Interupsi, timer dan firmware | interrupt routing, timer, ACPI/UEFI, recovery dari fault | `docs/os/interrupt-validation.md`, roadmap fase 51–70 | IMPLEMENTASI PARSIAL; validasi konfigurasi perangkat |
| 6 | Deteksi perangkat keras dan bus | enumerasi PCI/PCIe, identifikasi vendor/device, ACPI, resource ownership | fase PCI/MMIO 585–592 dan area driver | IMPLEMENTASI PARSIAL; inventaris perangkat nyata belum lengkap |
| 7 | Kerangka driver native | lifecycle driver, binding perangkat, interrupt, DMA/IOMMU, isolasi dan unload aman | area kernel/driver dan fase PCI 585–592 | IMPLEMENTASI PARSIAL; belum berarti dukungan perangkat luas |
| 8 | Driver penyimpanan | block device native, SATA/AHCI/NVMe atau perangkat yang dinyatakan, flush, timeout, recovery | fase 571–589 dan 576–583 untuk GPT/virtio block | IMPLEMENTASI PARSIAL; virtio bukan bukti SATA/NVMe fisik |
| 9 | Sistem berkas persisten | format, mount, baca/tulis, konsistensi, fsck/recovery, permission | area VFS, syscall file, fase 523–529, serta initramfs read-only metadata view Phase 652 | IMPLEMENTASI PARSIAL; initramfs hanya metadata read-only, belum rootfs persisten atau uji install/reboot/power-loss |
| 10 | Grafis dan tampilan | framebuffer/driver yang didukung, resolusi, mode pemulihan; akselerasi hanya bila terbukti | area desktop/boot display | IMPLEMENTASI PARSIAL; matriks GPU fisik wajib |
| 11 | Keyboard, mouse dan HID | USB HID/PS2 sesuai target, layout Indonesia, hotplug dan input recovery | area input/driver dan roadmap perangkat | IMPLEMENTASI PARSIAL; uji fisik wajib |
| 12 | Jaringan | Ethernet/Wi-Fi, DHCP, DNS, TCP/IP, reconnect, keamanan dan daftar chipset | pengaturan jaringan dan adapter host; driver native perlu diverifikasi | IMPLEMENTASI PARSIAL; UI jaringan bukan bukti driver native |
| 13 | Audio | enumerasi codec/perangkat, playback, capture, volume dan suspend/resume | area aplikasi/pengaturan audio jika tersedia | RANCANGAN/IMPLEMENTASI PARSIAL; perlu bukti driver native |
| 14 | USB dan periferal | USB host controller, storage, HID, printer/kamera sesuai daftar dukungan | area USB/driver dan roadmap perangkat | IMPLEMENTASI PARSIAL; tiap kelas perangkat punya gerbang uji |
| 15 | Manajemen daya | ACPI, shutdown/reboot, sleep/wake, thermal dan baterai bila relevan | area firmware/power | RANCANGAN/IMPLEMENTASI PARSIAL; uji perangkat fisik wajib |
| 16 | Layanan sistem dan IPC | service lifecycle, IPC terautentikasi, framing, izin, timeout dan revocation | fase 512–531; `src/host/` dan `src/runtime/os/` | TERUJI OTOMATIS pada beberapa kontrak; transport/provider native tetap perlu |
| 17 | Keamanan sistem | identitas tepercaya, privilege boundary, capability enforcement native, secure update, firewall dan audit | fase 518–531, 520–526 dan `docs/os/kernel-security.md` | IMPLEMENTASI PARSIAL; model TypeScript bukan enforcement Ring 0 |
| 18 | Desktop dan aplikasi bawaan | login/sesi, shell, file manager, settings, terminal, aplikasi inti dan stabilitas | `src/desktop/` dan katalog aplikasi | IMPLEMENTASI PARSIAL; backend host/native perlu dipisahkan dan dibuktikan |
| 19 | Installer, partisi dan pemulihan | konfirmasi target, GPT/EFI/BIOS sesuai dukungan, filesystem, rootfs, bootloader, rollback dan recovery | fase 571–575; `docs/os/PHASE-571-GPT-INSTALL-LAYOUT.md`, `PHASE-575-GPT-TRANSACTION-EXECUTOR.md` | IMPLEMENTASI PARSIAL; planner/metadata GPT bukan installer end-to-end |
| 20 | Builder ISO, update dan release | reproducible build, checksum/signature, BIOS/UEFI, artifact, upgrade/rollback, release notes | `scripts/make-iso`, `docs/os/PHASE-520-PC-ISO-RELEASE.md` | TERUJI QEMU untuk ISO boot tertentu; belum ISO installer produksi |

## Gerbang penerimaan lintas komponen

### A. Build dan boot

- Build bersih dari checkout repository yang tercatat.
- ISO memiliki checksum dan manifest versi.
- Boot BIOS/UEFI hanya untuk mode yang dinyatakan didukung.
- Sentinel kernel dan log serial berhasil dikumpulkan.
- Uji boot berulang dan kegagalan boot memiliki jalur pemulihan.

### B. Instalasi permanen

- Installer menampilkan model/kapasitas/identitas disk target dan meminta persetujuan eksplisit.
- Disk sistem host dan disk yang tidak dipilih tidak boleh disentuh.
- Partisi GPT/EFI dan jalur BIOS yang didukung diverifikasi baca-balik.
- Root filesystem, konfigurasi boot, dan boot entry benar-benar dipasang.
- Setelah media instalasi dilepas, PC boot dari SSD/HDD hasil instalasi.
- Uji restart, shutdown, pembaruan, rollback, recovery, dan persistensi data lulus.
- Uji destruktif dilakukan hanya pada disk uji khusus atau mesin virtual sekali pakai.

### C. Driver dan kompatibilitas PC

Setiap perangkat yang diklaim didukung harus dicatat dengan:
- vendor, model PC/motherboard, revisi firmware;
- PCI vendor/device ID atau identitas perangkat yang relevan;
- driver dan versi;
- fungsi yang diuji (deteksi, operasi, hotplug, suspend/resume bila relevan);
- hasil, log, keterbatasan dan regresi.

Jangan menulis “mendukung semua PC”. Terbitkan matriks perangkat yang benar-benar diuji. Mulai dari satu target referensi x86_64, kemudian perluas bertahap.

### D. Keamanan dan integritas

- Tidak ada operasi disk destruktif tanpa pemilihan target dan persetujuan eksplisit.
- Update memiliki verifikasi integritas dan mekanisme pemulihan.
- Batas privilege dan kapabilitas ditegakkan pada jalur native/kernel, bukan hanya simulasi TypeScript.
- Log keamanan tidak membocorkan rahasia atau kredensial.

## Format bukti setiap komponen

Untuk menandai suatu komponen TERUJI atau SIAP RILIS, lampirkan:
1. path kode dan commit/PR;
2. perintah pengujian yang dapat diulang;
3. hasil CI dan log/artifact;
4. konfigurasi QEMU atau identitas perangkat fisik;
5. hasil lulus/gagal dan bug terbuka;
6. batas dukungan yang diketahui.

## Urutan pengerjaan yang disarankan

1. Audit ulang implementasi yang sudah ada; jangan membuat modul duplikat.
2. Tutup kernel, proses, memori, interrupt, dan kontrak driver minimum.
3. Selesaikan block-device native dan filesystem persisten.
4. Selesaikan installer end-to-end dengan target disk virtual khusus dan recovery.
5. Buktikan install-to-disk lalu boot-from-disk pada QEMU.
6. Bangun matriks driver PC fisik: storage, input, display, Ethernet/Wi-Fi, audio dan USB.
7. Integrasikan desktop, keamanan, update, dan aplikasi bawaan pada sistem hasil instalasi.
8. Jalankan regresi penuh, buat ISO release bertanda versi, checksum, catatan rilis, dan dokumentasi pemulihan.

## Status rilis saat baseline dibuat

**BELUM SIAP UNTUK INSTALASI PERMANEN PRODUKSI.** Repository telah memiliki jalur build/boot ISO dan implementasi installer GPT bertahap, tetapi dokumentasi fase yang ada sendiri menegaskan bahwa ISO bootable bukan installer penuh. Klaim kesiapan baru boleh dibuat setelah gerbang A–D di atas dibuktikan.
