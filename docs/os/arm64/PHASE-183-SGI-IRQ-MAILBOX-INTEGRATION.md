# Phase 183 — Integrasi SGI dengan IRQ Runtime dan Mailbox CPU

## Tujuan

Menghubungkan jalur SGI GICv3 dengan IRQ runtime sehingga interrupt antar-CPU tidak lagi berhenti pada pengakuan interrupt generik. SGI diarahkan ke callback milik CPU yang sedang menerima interrupt, lalu callback mailbox mengonsumsi pesan yang ditujukan ke CPU tersebut.

## Implementasi

- IRQ runtime mengenali INTID SGI 0–15 sebelum jalur timer PPI.
- Handler SGI dapat diikat melalui `nusantara_arm64_irq_runtime_bind_ipi()` sebelum interrupt diaktifkan.
- Adapter `nusantara_arm64_ipi_handle_sgi()` memvalidasi nomor SGI dan mailbox CPU lokal.
- Bit pesan yang dikenal diproses satu per satu: reschedule, call-function, TLB shootdown, dan CPU stop.
- Pesan yang gagal diproses serta bit yang belum dikenal dikembalikan ke mailbox dengan atomic release agar tidak hilang.
- Setiap token interrupt non-spurious tetap dikirim ke EOI, termasuk SGI yang tidak dikenal atau gagal diproses.
- Ditambahkan uji host untuk pengiriman SGI ke IRQ runtime, dispatch mailbox, retensi pesan gagal, validasi SGI, dan EOI.

## Urutan integrasi

1. Siapkan mailbox dan callback pemroses pesan untuk CPU target.
2. Ikat callback melalui `nusantara_arm64_irq_runtime_bind_ipi()`.
3. Siapkan exception router CPU-local seperti Phase 176.
4. Aktifkan antarmuka CPU GIC dan konfigurasi SGI di redistributor sebelum membuka interrupt.
5. Saat SGI tiba, IRQ runtime mengakui token, memanggil callback, lalu melakukan EOI.

Callback dipanggil dalam konteks exception/interrupt. Callback kernel wajib singkat, tidak blocking, dan aman untuk konteks IRQ. Operasi berat harus dijadwalkan ke jalur aman yang sesuai.

## Batasan yang belum diselesaikan

- Belum ada konfigurasi GICR_ISENABLER0/IGROUPR0/priority SGI yang disambungkan ke startup setiap CPU.
- Belum ada callback reschedule yang benar-benar memicu perpindahan konteks pada CPU target.
- Belum ada implementasi call-function queue, TLB shootdown lintas CPU, atau penghentian CPU yang aman.
- Belum ada integrasi boot-main untuk membangun dan mengikat seluruh objek runtime per CPU.
- Belum ada bukti QEMU multi-core end-to-end atau validasi perangkat fisik.

Phase 183 menyelesaikan dispatch SGI ke mailbox melalui IRQ runtime; ini belum merupakan klaim scheduler SMP atau shootdown TLB yang siap produksi.
