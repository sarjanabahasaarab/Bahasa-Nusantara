# Phase 179 — GICv3 SGI/IPI transport

## Tujuan
Menambahkan kontrak pengiriman Software Generated Interrupt (SGI) GICv3 untuk komunikasi antar-CPU. Pengiriman dibatasi ke satu PE berdasarkan MPIDR affinity, tanpa broadcast implisit.

## Implementasi
- API `nusantara_gicv3_send_sgi()` menerima callback penulisan `ICC_SGI1R_EL1` dan callback ISB.
- Mengodekan Aff3, Aff2, Aff1, Aff0, Range Selector (RS), INTID SGI, dan target list sesuai format SGI1R.
- Mendukung Aff0 0–255 dengan RS = Aff0[7:4] dan bit target Aff0[3:0].
- Menolak SGI di luar rentang 0–15, MPIDR dengan bit di luar field affinity, serta transport yang tidak lengkap.
- Mengirim tepat satu target PE; tidak menggunakan IRM/broadcast.

## Pengujian
Host test memeriksa encoding Aff3/Aff2/Aff1/Aff0, RS nonzero, target-list bit, INTID boundary, MPIDR invalid, dan tidak ada penulisan pada input invalid.

## Batasan
Ini adalah transport SGI tingkat register, bukan bukti IPI end-to-end. Belum ada GICR discovery per-CPU, pemetaan redistributor berdasarkan MPIDR, handler SGI yang mengakui dan mengirim EOIR, mailbox antar-CPU, cache-coherency/platform barrier, atau QEMU SMP test. CPU sekunder Phase 178 juga belum dipanggil dari boot-main melalui PSCI.
