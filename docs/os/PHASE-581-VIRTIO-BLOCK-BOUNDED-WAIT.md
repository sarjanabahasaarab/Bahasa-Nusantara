# Phase 581 — VirtIO Block bounded completion wait

## Tujuan
Menyediakan lapisan tunggu completion berbatas waktu yang menggunakan dispatcher DMA Phase 549/560, tanpa mengubah aturan validasi atau kepemilikan descriptor yang sudah ada.

## Perilaku
- Memanggil `nus_virtio_blk_complete_next_dma` untuk memeriksa completion berikutnya.
- Menggunakan callback jam monotonik dan callback yield dari platform.
- Mengembalikan `1` saat batas waktu tercapai; request tetap outstanding dan entri used-ring tidak dikonsumsi.
- Mengembalikan `-2` jika callback yield gagal; error dispatcher diteruskan.
- Batas waktu wajib nonzero dan paling besar `INT64_MAX` tick agar penghitungan selisih unsigned aman untuk satu wrap counter.

## Batasan
Ini adalah kontrak host dan integrasi callback, bukan timer hardware, interrupt handler, scheduler, atau bukti perangkat nyata. Pemanggil tetap bertanggung jawab atas lifetime slot/buffer dan serialisasi dispatcher per queue. Timeout bukan pembatalan I/O: perangkat masih dapat menyelesaikan request setelah fungsi kembali.

## Validasi
Workflow Phase 581 mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan menjalankan tes host untuk timeout, yield failure, serta argumen timeout tidak valid. Tidak membuktikan I/O disk QEMU atau persistensi.
