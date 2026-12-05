# Phase 205 — IPI delivery acknowledgement

## Tujuan
Membedakan permintaan pengiriman SGI dari eksekusi handler dan keberhasilan pemrosesan pesan pada CPU tujuan.

## Implementasi
- Dua field sequence `request_seq` dan `ack_seq` menggunakan ruang reserved mailbox; ukuran dan alignment tetap satu cache line 64 byte.
- `nusantara_arm64_ipi_send_tracked()` menghasilkan token sequence setelah pesan dipasang dan sebelum publikasi/SGI.
- `nusantara_arm64_ipi_wait_ack()` melakukan polling acquire dengan batas iterasi.
- Handler hanya mengakui sequence jika seluruh pesan yang diambil berhasil diproses. Pesan gagal/tidak dikenal tetap pending dan tidak di-ack.
- API `nusantara_arm64_ipi_send()` tetap tersedia.

## Semantik dan batasan
Keberhasilan send hanya berarti publikasi dan penulisan SGI berhasil; bukan bukti target menerima interrupt. Keberhasilan wait_ack berarti handler target menjalankan callback pesan dan memublikasikan ack. Cache maintenance/barrier tetap tanggung jawab callback platform. Polling tidak melakukan yield. Belum ada bukti QEMU SMP atau perangkat fisik; tes menggunakan mock host.
