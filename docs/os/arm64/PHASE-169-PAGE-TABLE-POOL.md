# Phase 169 — Pool Page Table ARM64 yang Terbatas

## Implementasi

Phase 169 menambahkan pool halaman 4 KiB milik pemanggil untuk penyimpanan translation table ARM64. Pool menyediakan callback yang kompatibel dengan allocator tabel pada `mmu.c`, menghapus isi halaman sebelum digunakan, mengembalikan alamat fisik setiap halaman, dan menolak alokasi saat kapasitas habis.

Fungsi `nusantara_arm64_page_table_pool_init_mmu()` mengambil satu halaman sebagai root, lalu menginisialisasi MMU agar halaman berikutnya digunakan untuk tabel perantara.

## Kontrak keselamatan

- Storage harus merupakan RAM writable, aligned 4 KiB, dan kontigu secara fisik.
- Seluruh rentang fisik pool harus dicadangkan dari PMM sebelum pool dipakai.
- Pemanggil harus menyediakan pointer virtual writable yang valid untuk storage; API tidak menganggap alamat fisik sama dengan pointer virtual.
- Pool tidak membebaskan halaman. Reclaim memerlukan teardown translation table dan invalidasi TLB yang terkoordinasi.
- Kapasitas pool harus dihitung dari manifest pemetaan dan diuji; kehabisan pool membuat mapping gagal tanpa menulis di luar storage.
- Fase ini tidak mengalokasikan frame dari PMM, tidak memasang TTBR0, dan tidak mengaktifkan MMU.

## Validasi

Workflow strict C11 menguji root allocation, zeroing, mapping yang memerlukan tabel perantara, lookup, batas kapasitas, dan penolakan storage/physical range yang tidak valid.

## Batasan

Belum dihubungkan ke boot-main. Boot masih menggunakan MMU nonaktif. Sebelum integrasi, boot harus menyediakan pool fisik yang benar-benar dicadangkan dalam PMM, alias virtual writable yang valid, serta pemetaan identitas untuk semua instruksi, stack, DTB, UART, PMM bitmap, dan page-table storage saat transisi.
