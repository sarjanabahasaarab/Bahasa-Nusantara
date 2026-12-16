# Phase 149 — ARM64 Memory Map Normalization
## Implementasi
- Membaca entri FDT memreserve (alamat dan panjang 64-bit big-endian) hingga terminator nol/nol.
- Menolak header invalid, rentang nol/overflow, terminator di luar batas total size, dan kapasitas output yang kurang.
- Mengurutkan serta menggabungkan extent RAM tumpang tindih/bersebelahan.
- Mengurutkan reservation dan memotongnya ke irisan RAM; rentang firmware di luar RAM (misalnya MMIO) tidak diteruskan ke PMM.
- Buffer disediakan pemanggil; tanpa heap dan tanpa mutasi PMM.
## Batasan
Belum terhubung ke jalur boot image.S, belum mengumpulkan reservation kernel/DTB/bootloader secara otomatis, dan belum memanggil PMM. Pemanggil harus menggabungkan hasil FDT memreserve, /reserved-memory, kernel, DTB, dan boot data sebelum normalisasi. Belum menafsirkan no-map, reusable, status, ranges, atau dynamic allocation. Belum ada sertifikasi DTB firmware/perangkat fisik.
## Validasi
Workflow Phase 149 mengompilasi C11 ketat dan menguji sorting, coalescing, clipping, capacity, serta reserve map.
