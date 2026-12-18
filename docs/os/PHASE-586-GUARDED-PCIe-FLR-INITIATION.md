# Phase 586 — Inisiasi PCIe Function Level Reset dengan penjagaan

## Tujuan
Menyediakan API teruji untuk menginisiasi FLR hanya setelah prasyarat quiescence dinyatakan oleh driver dan Bus Master benar-benar terbaca nonaktif.

## Implementasi
- Mensyaratkan driver quiesced, seluruh permintaan DMA telah retired, interrupt dimatikan, dan sinkronisasi interrupt selesai.
- Memindai ulang PCIe capability dan memverifikasi FLR Capable.
- Membaca PCI Command dan menolak reset jika Bus Master masih aktif.
- Menulis bit FLR Initiate pada Device Control (capability offset + 0x08, bit 15).
- Melepaskan transport lock sebelum menunggu minimal 100.000 mikrodetik.
- Tidak mengakses kembali configuration space selama interval tunggu.

## Makna hasil
Return 0 hanya berarti permintaan FLR telah dikirim dan interval diam minimum pasca-FLR telah berlalu. Ini bukan bukti perangkat telah siap, terenumerasi ulang, atau aman menerima DMA. Driver wajib melakukan pemeriksaan ulang identitas, BAR, queue, interrupt, dan inisialisasi perangkat sebelum mengaktifkan Bus Master kembali.

## Batas keselamatan
Bendera quiescence merupakan pernyataan dari pemanggil, bukan hasil pembuktian otomatis kernel. Menonaktifkan Bus Master tidak dengan sendirinya membuktikan transaksi DMA tertunda telah selesai. Jangan membebaskan atau menggunakan ulang buffer DMA hanya berdasarkan hasil fungsi ini.

## Pengujian
Workflow mengompilasi strict C11 dengan `-Wall -Wextra -Werror -pedantic` dan menjalankan mock config-space. Kasus mencakup FLR berhasil, Bus Master masih aktif, FLR tidak didukung, prasyarat DMA tidak lengkap, BDF tidak valid, serta callback tunggu hilang. Tidak menjalankan port I/O nyata, QEMU, atau perangkat fisik.
