# Komponen 08 — Driver penyimpanan

## Implementasi native yang tersedia

`src/runtime/os/components/08-block-range.[ch]` sekarang menyediakan kontrak block-device I/O yang menerima backend melalui callback. Kontrak ini tidak mengklaim bahwa driver SATA, NVMe, atau virtio sudah terpasang.

API:
- `nus_block_device_validate`: memvalidasi kapasitas, ukuran blok, mode read-only, dan callback wajib.
- `nus_block_range_device_read`: memeriksa LBA, overflow/ukuran buffer, lalu meneruskan pembacaan ke backend.
- `nus_block_range_device_write`: memeriksa batas dan buffer, menolak perangkat read-only, lalu meneruskan penulisan.
- `nus_block_device_flush`: meneruskan flush atau mengembalikan `NUS_BLOCK_UNSUPPORTED` jika backend tidak menyediakan fungsi tersebut.
- Status `NUS_BLOCK_IO_ERROR` memastikan kegagalan backend tidak disamarkan sebagai sukses.

Callback backend mengembalikan nol saat berhasil dan nilai nonnol saat gagal. Ukuran transfer dihitung dari jumlah blok dan ukuran blok setelah validasi, bukan dipercaya dari pemanggil.

## Pengujian

`pengujian/os/uji_block_device_io_native.c` menggunakan fake disk statis untuk menguji round-trip baca/tulis, batas kapasitas, buffer kurang, perangkat read-only, flush yang tidak didukung, serta kegagalan callback. Runner `pengujian/os/uji_20_komponen_native.sh` mengompilasinya dengan C11 dan peringatan ketat.

## Batas yang belum selesai

- Belum ada driver perangkat keras SATA/AHCI, NVMe, atau virtio-blk yang dibuktikan berjalan pada mesin target.
- Belum ada DMA mapping, interrupt completion, antrean request asinkron, timeout, retry, atau recovery perangkat.
- Belum ada integrasi penuh dengan mount/filesystem dan installer GPT.
- Belum ada pengujian QEMU block-device end-to-end atau perangkat fisik yang tercatat.

## Kriteria penerimaan perangkat nyata

Enumerasi perangkat; pembacaan kapasitas/ukuran blok; I/O read/write/flush; timeout dan recovery; verifikasi data setelah reboot; serta bukti log QEMU atau identitas hardware.

## Riwayat

- Perubahan ini menambahkan abstraksi callback block device dan tes kontrak native. Ini adalah lapisan integrasi host-testable, bukan klaim driver storage hardware siap produksi.
