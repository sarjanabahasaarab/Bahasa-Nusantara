# Phase 669 — ARM64 SMP PMM contention validation

## Tujuan

Phase 667 menyediakan adapter PMM ARM64 yang menyimpan DAIF, memask IRQ lokal,
dan menggunakan atomic acquire/release. Phase 668 memasang adapter tersebut
pada jalur boot BSP. Kedua perubahan itu belum membuktikan bahwa dua PE benar-
benar dapat memakai allocator yang sama tanpa korupsi bitmap.

Phase ini memperluas uji QEMU SMP Phase 524 untuk menguji allocator produksi
dan guard produksi secara bersamaan pada dua Cortex-A57.

## Pengujian

1. Inisialisasi satu physical-frame allocator bersama pada BSP.
2. Pasang `nusantara_arm64_pmm_guard_init()` sebelum CPU sekunder dijalankan.
3. Jalankan CPU sekunder melalui PSCI dan tunggu status ONLINE.
4. BSP dan PE sekunder masing-masing mengalokasikan 128 frame tanpa membebaskan
   frame sampai kedua batch selesai.
5. Bandingkan seluruh hasil untuk memastikan tidak ada alamat frame ganda.
6. Bebaskan seluruh 256 frame dan pastikan penghitung free kembali sama dengan
   total frame.

Pengujian menggunakan `physical-frame-allocator.c` dan
`arm64-pmm-guard.c` yang sama dengan implementasi runtime, bukan mutex tiruan.
Workflow membangun image freestanding dan menjalankannya dengan QEMU
`-smp 2`.

## Bukti lulus

Serial log wajib berisi:
- `NUSANTARA_ARM64_SMP_PMM_GUARD_INSTALLED`
- `NUSANTARA_ARM64_SMP_SECONDARY_PMM_BATCH_OK`
- `NUSANTARA_ARM64_SMP_PMM_CONTENTION_PASSED`

Kegagalan alokasi, batch yang tumpang tindih, kegagalan free, atau selisih
penghitung akan membuat workflow gagal.

## Batasan

Ini adalah validasi kontensi PMM lintas dua PE pada harness QEMU terisolasi.
Ini belum mengaktifkan startup SMP di jalur boot desktop ARM64 produksi,
belum menguji lebih dari dua PE, dan bukan validasi perangkat keras fisik.
FIQ/SError handler tetap tidak boleh memanggil PMM.
