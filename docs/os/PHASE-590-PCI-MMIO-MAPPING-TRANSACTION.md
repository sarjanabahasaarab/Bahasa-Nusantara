# Phase 590 — Transaksi pemetaan MMIO PCI

## Tujuan
Menyediakan kontrak siklus hidup pemetaan MMIO yang menghubungkan rentang tervalidasi Phase 589 dengan backend virtual-memory platform, tanpa mengasumsikan bahwa alamat fisik dapat langsung didereferensikan.

## Implementasi
- Backend wajib menyediakan callback reservasi ruang alamat virtual, pemetaan, pelepasan pemetaan, dan pelepasan reservasi.
- Pemetaan meminta alignment halaman 4 KiB dan kebijakan cache perangkat.
- Status eksplisit EMPTY, RESERVED, dan ACTIVE menjaga keadaan ketika rollback gagal.
- Jika pemetaan gagal, reservasi virtual dibatalkan. Jika pembatalan gagal, status RESERVED dipertahankan agar dapat dicoba kembali.
- Saat penghancuran, kegagalan unmap mempertahankan status ACTIVE; kegagalan release mempertahankan status RESERVED.
- Operasi destroy dapat diulang untuk menyelesaikan pembersihan.

## Batas keselamatan dan integrasi
Ini adalah transaksi orkestrasi dengan backend callback, bukan implementasi page-table x86_64. Backend produksi wajib benar-benar memesan VA, memasang PTE dengan atribut cache Device/UC yang sesuai arsitektur, menerapkan pembatasan izin, melakukan TLB shootdown/sinkronisasi yang diperlukan, dan mengembalikan galat secara akurat. Pemanggil wajib melakukan serialisasi terhadap hot-plug dan perubahan page table.

Modul ini tidak mengaktifkan PCI Memory Space atau Bus Master, tidak melakukan DMA, tidak membaca/menulis register perangkat, dan tidak membuktikan bahwa alamat BAR tidak konflik dengan resource lain. Jangan menghubungkan callback dummy ke perangkat nyata.

## Pengujian
Workflow mengompilasi strict C11 dengan `-Wall -Wextra -Werror -pedantic` dan menguji pemetaan berhasil, rollback, kegagalan unmap, kegagalan release, retry cleanup, alamat VA tidak sejajar, dan metadata rentang rusak. Tes menggunakan backend tiruan, bukan QEMU atau perangkat fisik.
