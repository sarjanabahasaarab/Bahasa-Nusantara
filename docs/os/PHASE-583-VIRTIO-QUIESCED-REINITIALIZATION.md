# Phase 583 — VirtIO queue dan descriptor pool setelah quiescence

## Tujuan
Menyediakan satu pintu API untuk menginisialisasi ulang software split queue dan descriptor ownership setelah lapisan platform menyatakan DMA perangkat benar-benar berhenti.

## Perilaku
- Menolak pemanggilan sebelum `dma_quiesced == 1`, meskipun seluruh request sudah selesai secara normal.
- Memastikan guard mengizinkan pelepasan buffer sebelum menyentuh queue memory.
- Memvalidasi ukuran queue, kapasitas owner table, dan rentang DMA minimum.
- Menginisialisasi ulang ring, indeks software, penghitung outstanding, descriptor, dan owner table.
- Memungkinkan alokasi descriptor baru setelah proses reinitialisasi berhasil.

## Batasan keselamatan
Fungsi ini tidak menghentikan perangkat, menonaktifkan PCI Bus Master, melakukan reset PCI, atau menyinkronkan interrupt. Empat tindakan tersebut tetap tanggung jawab lapisan platform; nilai guard adalah bukti/assertion dari caller. Jangan panggil fungsi ini ketika perangkat masih dapat melakukan DMA. API ini juga tidak membuktikan koherensi cache atau pemetaan DMA perangkat nyata.

## Pengujian
Workflow mengompilasi strict C11 dan memeriksa penolakan sebelum quiescence, penerimaan setelah bukti quiescence lengkap, ring/descriptor bersih, dan alokasi descriptor setelah reset software. Pengujian host bukan validasi hardware atau QEMU.
