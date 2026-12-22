# Phase 52 — Alokasi rentang stack kernel per-thread

## Perubahan yang diimplementasikan

- Setiap objek `Thread` yang menggunakan alokasi default memperoleh basis rentang stack kernel virtual yang monotonik dan berbeda.
- Rentang default memakai ukuran stack dari `KernelABI.KERNEL_STACK_SIZE_BYTES` (16 KiB).
- Setiap rentang diberi jarak virtual minimal 4 KiB sebagai slot guard.
- Alokasi menolak ukuran yang bukan integer aman, lebih kecil dari satu halaman, atau tidak selaras 4 KiB.
- Konstruktor juga memvalidasi basis stack eksplisit: harus berada di higher-half kernel, page-aligned, dan seluruh rentangnya tidak boleh melewati batas alamat kernel.
- Registry reservasi menolak rentang stack yang sama maupun yang beririsan, termasuk benturan antara alokasi otomatis dan basis eksplisit. Reservasi juga mencakup guard gap 4 KiB sehingga stack eksplisit tidak dapat ditempatkan di area yang seharusnya dibiarkan kosong.
- Alokasi otomatis dan reservasi eksplisit dicatat sebagai rentang aktif secara monotonik; pelepasan/reuse belum tersedia karena siklus hidup thread belum terhubung ke allocator stack.
- Pengujian Phase 54 memeriksa keunikan basis/puncak stack, jarak guard, penolakan ukuran tidak valid, dan penolakan rentang yang bertumpuk.

## Batas implementasi — jangan salah mengartikan

Ini **belum merupakan alokasi stack fisik atau pemetaan page table**. Kode ini hanya mengelola rentang alamat virtual yang direncanakan untuk setiap TCB. Sebelum thread dijalankan pada CPU nyata, subsistem memori masih harus:

1. mengalokasikan frame fisik untuk stack;
2. memetakan halaman stack dengan hak akses kernel yang benar;
3. membiarkan guard page tidak terpetakan;
4. memastikan pelepasan frame dan invalidasi TLB saat thread dihancurkan;
5. menghubungkan stack aktif ke TSS.RSP0 dan area GS CPU-local secara atomik pada jalur context switch.

Scheduler TypeScript saat ini masih merupakan model pengelolaan antrean/konteks, bukan implementasi instruksi context switch native. Karena itu perubahan ini tidak mengklaim SMP, preemption bare-metal, atau stack per-thread yang sudah aktif di perangkat keras.

## Bukti penerimaan

Pengujian byte mesin Phase 54 dan sepuluh pemeriksaan stack (54.8–54.17) berjalan melalui skrip yang telah tercantum dalam `npm test`. Build, typecheck, dan QEMU tetap menjadi gerbang CI; statusnya harus dibaca dari hasil workflow PR, bukan diasumsikan.


## Implementasi backend native PMM/PTE (jembatan awal)

Backend C awal tersedia pada:
- `src/runtime/os/arch/x86_64/kernel-stack-pmm.h`
- `src/runtime/os/arch/x86_64/kernel-stack-pmm.c`

Satu objek backend mengelola satu stack thread dengan metadata frame yang disediakan pemanggil. Backend mengalokasikan frame melalui PMM, memetakan tiap halaman melalui `nus_x86_64_pt_map_kernel_stack_page`, dan melepasnya melalui API unmap yang memeriksa alamat fisik yang diharapkan. Rentang virtual harus page-aligned, canonical higher-half, memiliki satu halaman guard di kedua sisi, dan tidak boleh melebihi kapasitas metadata. Bila map/unmap/free gagal, kepemilikan frame yang belum selesai dipertahankan agar pelepasan dapat dicoba ulang.

Workflow `native-kernel-stack-pmm.yml` mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` serta ASan/UBSan dan menguji validasi rentang/capacity.

**Batas yang masih terbuka:** backend ini belum dipasang ke jalur boot allocator/kernel heap, belum menjadi adaptor yang dipanggil oleh `KernelStackManager` TypeScript, belum dihubungkan ke siklus hidup thread/scheduler/TSS, dan belum diuji dengan page table aktif di QEMU atau perangkat keras. Callback invalidasi sinkron SMP wajib disediakan oleh integrator; backend menolak konfigurasi yang hanya menyediakan invalidasi lokal. Karena itu ini adalah jembatan native yang dapat diuji, bukan klaim bahwa proteksi stack hardware sudah aktif di sistem.
