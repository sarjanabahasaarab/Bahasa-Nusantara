# Phase 211 — Local IPI handler and SGI activation

## Tujuan

Menghubungkan IRQ runtime per-CPU dengan konfigurasi SGI lokal GICv3. Helper ini memastikan handler dipasang sebelum SGI diaktifkan.

## API

`nusantara_arm64_smp_ipi_local_enable()` harus dipanggil dari PE target dan memeriksa:

- objek per-CPU aktif melalui `TPIDR_EL1` (atau host test shim) dan logical ID yang diharapkan;
- mailbox beralignment 64 byte, magic, status ready, dan logical ID yang sama;
- IRQ runtime serta Distributor, Redistributor, dan CPU interface GIC sudah siap;
- INTID merupakan SGI 0–15.

Setelah preflight, helper mengikat callback melalui `nusantara_arm64_irq_runtime_bind_ipi()`, kemudian mengaktifkan SGI lokal melalui `nusantara_gicv3_enable_sgi()`.

## Urutan platform

1. Jalankan bootstrap per-CPU dan pasang objek per-CPU sebagai current.
2. Siapkan GIC Redistributor dan CPU interface lokal.
3. Inisialisasi mailbox untuk CPU yang sama.
4. Panggil helper ini pada PE tersebut.
5. Baru izinkan pengirim mengirim SGI ke MPIDR target.

## Batasan

Ini adalah integrasi lokal dan contract test host. Helper tidak melakukan dispatch ke PE lain, tidak memverifikasi MPIDR hardware terhadap mailbox (platform wajib memasok mailbox yang benar), tidak memasang vector table, tidak mengaktifkan IRQ global pada DAIF, dan tidak membuktikan IPI lintas-PE di QEMU/perangkat fisik. Callback publish tetap bertanggung jawab atas cache maintenance dan barrier yang diperlukan.
