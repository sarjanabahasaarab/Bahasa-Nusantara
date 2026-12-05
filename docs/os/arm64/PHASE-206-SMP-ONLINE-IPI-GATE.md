# Phase 206 — Gerbang IPI untuk CPU sekunder yang ONLINE

## Tujuan
Menggabungkan status bootstrap CPU sekunder, kesiapan lokal GICv3, mailbox CPU, pengiriman SGI, dan acknowledgment menjadi satu API fail-closed.

## Implementasi
- API `nusantara_arm64_smp_ipi_send_online()` hanya menerima target yang state bootstrap-nya ONLINE.
- Memastikan Distributor, Redistributor, dan CPU interface target telah ditandai siap.
- Memastikan mailbox sesuai logical ID dan MPIDR target.
- Mengunci satu slot mailbox untuk satu permintaan end-to-end; pengiriman bersamaan ditolak dengan `MAILBOX_BUSY`.
- Mengirim pesan melalui tracked IPI, lalu menunggu acknowledgment dengan batas polling.
- Melepas lock hanya setelah ACK sequence yang sesuai teramati. Kegagalan publish/transport atau timeout mempertahankan lock (fail-closed) sampai platform melakukan pemulihan dan inisialisasi ulang mailbox.

## Makna ACK
Status ACKNOWLEDGED berarti callback pesan pada handler target berhasil diselesaikan dan ack sequence diterbitkan. Status ini lebih kuat daripada sekadar PSCI CPU_ON sukses atau register SGI ditulis.

## Batasan
Pengujian fase ini memakai transport mock yang memanggil handler target secara sinkron untuk memeriksa kontrak integrasi, termasuk penolakan pengiriman nested saat mailbox sedang dipakai. Ini bukan QEMU SMP atau bukti eksekusi pada PE fisik yang berbeda. Cache maintenance/barrier tetap tanggung jawab publish callback. Boot-main belum mengorkestrasi seluruh lifecycle SMP. QEMU multi-core nyata tetap menjadi gerbang validasi berikutnya.
