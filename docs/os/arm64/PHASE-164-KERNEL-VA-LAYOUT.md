# Phase 164 — Kontrak Tata Letak Alamat Virtual Kernel ARM64

## Tujuan
Menyediakan validasi terpusat untuk lima rentang virtual yang harus dipisahkan: image kernel, stack, heap, page table, dan jendela framebuffer.

## Aturan validasi
- Setiap rentang wajib hadir tepat satu kali.
- Base dan panjang harus selaras 4 KiB dan panjang tidak boleh nol.
- Semua rentang harus berada di bawah batas VA 48-bit yang digunakan konfigurasi MMU saat ini.
- Tidak boleh ada dua rentang yang saling tumpang tindih.
- Jendela framebuffer hanya dapat diambil setelah seluruh layout tervalidasi.

## Integrasi dan batasan
Alamat diberikan oleh platform/linker; modul ini tidak menetapkan alamat produksi dan tidak mengubah page table. Nilai uji menggunakan rentang contoh untuk memverifikasi kontrak, bukan rekomendasi layout final perangkat keras. Modul ini belum dipanggil oleh boot-main, belum mengaktifkan MMU, dan belum menampilkan piksel. Integrasi produksi harus terlebih dahulu menetapkan linker script, pemetaan kernel, stack, heap, serta page-table allocator yang konsisten.
