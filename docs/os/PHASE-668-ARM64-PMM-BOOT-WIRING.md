# Phase 668 — ARM64 PMM guard bootstrap wiring

## Perubahan

Phase 667 menambahkan adapter PMM AArch64. Fase ini mengaktifkannya pada jalur
boot ARM64 yang sesungguhnya:

1. FDT divalidasi dan PMM diinisialisasi dari peta RAM/reservasi.
2. Setelah sentinel `NUSANTARA_ARM64_PMM_BOOTSTRAP_OK`, boot BSP memasang
   `nusantara_arm64_pmm_guard_init()`.
3. Jika pemasangan gagal, boot dihentikan dengan sentinel kegagalan; tidak ada
   operasi PMM berikutnya yang diizinkan.
4. Hanya setelah guard terpasang, boot membaca penghitung frame, menjalankan
   smoke test alokasi/bebas, dan menyiapkan page-table pool.

Objek guard memiliki storage statis sehingga masa hidupnya melampaui allocator.
Build image ARM64 sekarang menautkan adapter sebagai bagian dari image native.

## Validasi QEMU

Workflow Phase 668 membangun Image ARM64 lengkap dan menjalankannya di QEMU
virt. Log serial harus memuat sentinel PMM bootstrap, guard installed,
PMM counts valid, dan PMM ready. Dengan demikian tes memeriksa urutan wiring
runtime, bukan hanya keberadaan simbol di object file.

## Batasan

Pemasangan guard pada BSP membuat setiap operasi PMM berikutnya terserialisasi
dan aman terhadap re-entrancy IRQ lokal. Ini belum mengaktifkan startup CPU
sekunder, belum membuktikan kontensi PMM lintas-PE, dan tidak mengizinkan FIQ
atau SError handler memanggil PMM. Akses PMM SMP tetap harus menunggu integrasi
secondary CPU dan pengujian multicore QEMU tersendiri.
