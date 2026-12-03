# Phase 207 — Integrasi trampoline CPU sekunder ke Image ARM64

## Tujuan

Membuat entry CPU sekunder dan kontrak bootstrap yang sudah tersedia pada Phase 177–206 benar-benar menjadi bagian dari artefak kernel ARM64 produksi. Tahap ini menutup celah build/link yang sebelumnya membuat `nusantara_arm64_secondary_entry` tidak tersedia di Image utama.

## Perubahan

- Build Image ARM64 kini mengompilasi `secondary-entry.S`.
- Build Image ARM64 kini menautkan `secondary-boot.c`, `percpu.c`, dan `psci.c`.
- Pemeriksaan simbol pasca-link memastikan `_start`, `nusantara_arm64_secondary_entry`, `nusantara_arm64_secondary_bootstrap`, dan `nusantara_arm64_psci_cpu_on` hadir pada ELF sebelum Image biner dibuat.

## Validasi

Workflow boot ARM64 Phase 92 tetap membangun Image dan menjalankannya di QEMU virt. Pemeriksaan simbol baru berjalan pada setiap build Image yang memakai skrip ini. QEMU boot sentinel tetap menjadi bukti boot CPU utama.

## Batasan yang sengaja dipertahankan

Phase ini hanya memastikan kode trampoline, bootstrap CPU sekunder, dan PSCI tertaut ke Image. Phase ini **belum** memanggil PSCI CPU_ON dari `boot-main`, belum menginisialisasi GIC Redistributor/CPU interface pada CPU sekunder, belum memasang handler SGI di jalur boot, dan belum membuktikan komunikasi antar-CPU sungguhan di QEMU. Kehadiran simbol bukan bukti bahwa CPU sekunder telah online.

## Langkah berikutnya

Phase 208 harus mengintegrasikan discovery CPU/PSCI FDT, pemetaan alamat fisik/virtual yang benar, alokasi stack/per-CPU descriptor, dan publikasi cache-coherent ke orkestrasi boot. Setelah itu, Phase 209 dapat menambahkan QEMU SMP end-to-end dengan PSCI CPU_ON dan SGI yang benar-benar diterima CPU target.
