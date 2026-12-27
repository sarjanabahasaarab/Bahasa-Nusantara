# Phase 667 — AArch64 PMM IRQ-safe guard

## Tujuan

Menyediakan adapter AArch64 bagi kontrak sinkronisasi PMM Phase 665. Adapter
menggunakan primitive atomik acquire/release dan register exception mask DAIF
EL1, tanpa mengimpor implementasi x86_64.

## Perilaku

- Membaca dan menyimpan DAIF sebelum mengambil lock.
- Memask IRQ lokal melalui `msr daifset, #2` sebelum spin.
- Menggunakan atomic exchange acquire untuk memperoleh lock lintas-PE.
- Melepaskan lock dengan atomic store release.
- Mengembalikan seluruh DAIF yang tersimpan melalui `msr daif, <token>`.
- Menolak inisialisasi berulang dan menginstal callback melalui API PMM generik.

## Prasyarat integrasi

Panggil `nusantara_arm64_pmm_guard_init()` pada bootstrap PE di EL1 setelah
PMM siap dan sebelum CPU sekunder dapat memanggil PMM. Objek guard harus
zero-initialized dan hidup selama allocator. Inisialisasi ulang PMM/guard
hanya boleh dilakukan saat semua pemanggil quiescent.

## Batas keselamatan

- Kode ini hanya valid pada AArch64 EL1; bukan EL0 atau EL2.
- IRQ lokal dimask saat memegang lock. FIQ dan SError tidak dimask oleh
  instruksi `daifset, #2`; handler FIQ/SError dilarang memanggil PMM.
- Mask IRQ tidak menggantikan sinkronisasi lintas-PE; atomic acquire/release
  tetap diperlukan.
- Fase ini menambahkan adapter dan pemeriksaan cross-compile/kontrak. Belum
  memasangnya ke jalur boot ARM64 produksi dan belum membuktikan kontensi
  PMM lintas-PE pada QEMU/hardware.
- Jangan mengaktifkan akses PMM SMP ARM64 sebelum adapter diinisialisasi
  setelah bootstrap PMM dan sebelum secondary PE dilepas.

## Validasi

Workflow Phase 667 menjalankan pemeriksaan kontrak sumber dan kompilasi
freestanding AArch64 dengan warning sebagai error. Validasi tersebut
membuktikan kode dapat dirakit untuk target AArch64, bukan eksekusi hardware.
