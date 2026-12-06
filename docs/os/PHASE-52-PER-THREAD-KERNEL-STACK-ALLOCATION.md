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
