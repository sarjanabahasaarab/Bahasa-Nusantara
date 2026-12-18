# Phase 589 — Validasi rentang BAR MMIO PCI

## Tujuan
Memastikan alamat BAR dan ukuran rentang yang diberikan oleh sumber tepercaya dapat direpresentasikan tanpa overflow dan berada dalam batas alamat fisik CPU sebelum tahap pemetaan MMIO.

## Implementasi
Fungsi `nus_pci_validate_mmio_bar_range` menerima hasil pembacaan BAR, ukuran BAR yang telah ditetapkan oleh sumber tepercaya, dan lebar alamat fisik CPU. Fungsi memvalidasi:
- BAR merupakan memory BAR yang telah dialokasikan.
- Ukuran bukan nol dan merupakan pangkat dua.
- Alamat dasar sejajar terhadap ukuran.
- Penjumlahan alamat akhir tidak overflow.
- Byte terakhir berada dalam rentang alamat fisik yang didukung.

Ukuran BAR tidak ditebak dari alamat dasar dan tidak diperoleh melalui destructive BAR sizing. Pemberi ukuran wajib memastikan nilainya benar berdasarkan sumber platform yang tepercaya.

## Batas keselamatan
Fungsi ini hanya validasi aritmetika. Fungsi tidak memetakan MMIO, tidak membuat pemetaan page table, tidak mengklaim rentang bebas dari konflik, tidak memesan resource pada allocator, tidak mengaktifkan PCI Memory Space atau Bus Master, dan tidak dereferensi alamat fisik. Integrasi berikutnya wajib menghubungkan validasi ini dengan resource allocator dan pemetaan MMIO yang memiliki rollback serta pembatasan akses.

## Pengujian
Workflow mengompilasi strict C11 dengan `-Wall -Wextra -Werror -pedantic`. Tes mencakup rentang valid, ukuran tidak sejajar/bukan pangkat dua, BAR I/O/tidak dialokasikan, batas alamat fisik, overflow, lebar alamat tidak valid, dan keluaran null. Tes host mock bukan bukti QEMU atau perangkat fisik.
