# Audit Rilis dan Matriks Dukungan NUSANTARA OS

Tanggal audit: 25 Desember 2026  
Branch audit: `work/iso-release-audit-20261225`  
Baseline: branch `main` pada saat branch audit dibuat.

## Kesimpulan

Jalur ISO PC x86_64 sudah memiliki skrip build dan workflow CI khusus Phase 520. Workflow itu membangun kernel Multiboot2, memerlukan modul GRUB UEFI, memeriksa katalog El Torito, men-boot ISO melalui QEMU, dan mengunggah artefak dengan checksum.

Image Phase 520 **bukan installer permanen**. Dokumen Phase 520 menyatakan bahwa image ditujukan untuk validasi boot kernel. Phase 571 adalah perencana tata letak GPT dan secara eksplisit tidak menulis disk, membuat filesystem, menyalin root filesystem, atau memasang bootloader.

## Pemeriksaan saat audit

- Repository: `sarjanabahasaarab/Bahasa-Nusantara`, branch default `main`.
- PR #1266 sedang terbuka dan memperbaiki jalur skrip pengujian namespace berjurnal. Perubahan itu tidak disentuh.
- CI Phase 520 mempunyai workflow terpisah `.github/workflows/iso-release-hardening-phase520.yml`.
- Pada 25 Desember 2026, run Phase 520 terbaru yang ditemukan (run #1737, commit `89a760e`) berakhir gagal. Log job perlu diperiksa untuk menentukan sebab; status gagal tidak boleh dianggap sebagai bukti kegagalan skrip ISO tertentu.
- Run CI OS PR #1266 mempunyai job pemeriksaan statis yang lulus, sementara job lain masih berjalan pada saat audit.
- Belum ada GitHub Release yang diterbitkan pada saat audit.
- Kesiapan ISO installer produksi belum terbukti.

## Matriks dukungan yang boleh dinyatakan

| Target | Status bukti | Pernyataan yang aman |
|---|---|---|
| PC x86_64 melalui QEMU | Workflow boot ISO dan sentinel disediakan; status run terbaru gagal | Jalur validasi tersedia; kelulusan commit terkini perlu CI hijau |
| PC BIOS fisik | Belum ada bukti perangkat fisik dalam audit ini | Belum tersertifikasi |
| PC UEFI fisik | Modul GRUB UEFI diwajibkan pipeline ISO; belum ada bukti fisik | Dukungan firmware fisik belum tersertifikasi |
| Instalasi ke SSD/HDD | GPT planner dan phase lain ada; belum ada bukti install-to-disk end-to-end | Belum siap instalasi permanen |
| ARM64/tablet | Jalur boot dan desktop ARM64 sedang dikembangkan; MMU dan pemetaan aktif punya gap terdokumentasi | Jangan gunakan ISO x86_64 pada tablet ARM64 |
| Ponsel | Perlu SoC, firmware, driver, layar, modem, baterai, dan boot chain per model | Belum ada image universal ponsel |

## Gerbang rilis ISO berikutnya

1. Dapatkan CI hijau pada commit yang akan dirilis untuk build kernel, ISO BIOS/UEFI, QEMU boot, dan checksum.
2. Pastikan artifact ISO yang diunduh adalah artifact dari run sukses dan cocok dengan SHA-256 yang dipublikasikan.
3. Tambahkan manifest rilis berisi versi, commit, target arsitektur, mode boot yang diuji, toolchain, checksum, dan batas dukungan.
4. Pisahkan image live/boot validation dari installer.
5. Jangan mengaktifkan langkah penulisan disk sebelum ada installer end-to-end yang mengharuskan target disk eksplisit, menampilkan identitas disk, meminta persetujuan destruktif, memvalidasi ulang target, dan mempunyai recovery.
6. Jalankan pengujian install-to-disk lalu boot-from-disk dalam VM disposable; baru setelah itu lakukan pengujian fisik pada perangkat uji khusus.

## Aturan kontribusi untuk audit ini

Dokumen ini hanya mencatat status dan gerbang penerimaan. Tidak memodifikasi kernel, driver, workflow, installer, atau skrip milik kontributor lain. Perubahan implementasi harus dibuat dalam PR terpisah dan diuji pada commit yang sama.
