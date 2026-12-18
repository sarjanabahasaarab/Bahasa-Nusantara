# Phase 577 — Verifikasi Fitur FLUSH yang Benar-Benar Dinegosiasikan

## Tujuan
Menghilangkan ketergantungan jalur submit FLUSH DMA pada boolean yang hanya dinyatakan oleh pemanggil. Pengiriman FLUSH harus memeriksa status perangkat dan register fitur driver pada common configuration VirtIO PCI.

## Implementasi
- Menambahkan `nus_virtio_pci_has_negotiated_feature()` untuk membaca ulang `device_status` dan register `driver_feature` pada halaman fitur yang sesuai.
- Fitur dianggap aktif hanya bila ACKNOWLEDGE, DRIVER, FEATURES_OK, dan DRIVER_OK aktif serta FAILED dan DEVICE_NEEDS_RESET tidak aktif.
- `nus_virtio_blk_submit_flush_dma()` kini menerima common configuration I/O dan memverifikasi bit `VIRTIO_BLK_F_FLUSH` (bit 9) sebelum menyiapkan atau memublikasikan permintaan.
- Jalur persiapan metadata murni tetap tersedia untuk pengujian unit, tetapi bukan bukti bahwa perangkat telah dinegosiasikan.
- Menambahkan pengujian host untuk fitur hilang, status belum DRIVER_OK, perangkat perlu reset, FAILED, dan penolakan FEATURES_OK.

## Batasan
- Pengujian host memakai register tiruan; ini belum membuktikan perangkat QEMU atau perangkat fisik.
- Pemanggil tetap bertanggung jawab atas reset, ACKNOWLEDGE/DRIVER, pemetaan BAR, dan urutan lifecycle yang sah.
- Belum ada pembuktian DMA nyata, penyelesaian permintaan, flush ke media, atau persistensi setelah power-cycle.
- ISO NUSANTARA OS belum dinyatakan siap instalasi.
