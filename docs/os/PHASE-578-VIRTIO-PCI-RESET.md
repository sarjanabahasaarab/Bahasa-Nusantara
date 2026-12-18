# Phase 578 — VirtIO PCI Reset dan Driver Handshake

## Perubahan
- Reset perangkat melalui `device_status = 0` dan menunggu status nol dengan batas polling eksplisit.
- Menolak batas polling nol dan mengembalikan timeout jika status tidak pernah nol.
- Memulai handshake baru dengan urutan ACKNOWLEDGE, verifikasi baca-balik, DRIVER, verifikasi baca-balik.
- Tidak melanjutkan bila perangkat tidak berada pada status awal nol atau menolak transisi status.
- Menambahkan pengujian kontrak host dan workflow CI C11 ketat.

## Batasan keselamatan dan integrasi
Reset membatalkan antrean dan permintaan yang sedang berjalan. Integrator WAJIB menghentikan I/O dan memastikan tidak ada permintaan outstanding sebelum reset. Modul ini tidak melakukan PCI discovery, BAR mapping, bus mastering, DMA, queue setup, interrupt setup, atau akses disk nyata. Pengujian memakai register tiruan dan bukan bukti QEMU/perangkat fisik.
