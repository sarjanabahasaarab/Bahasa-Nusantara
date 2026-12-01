# Phase 182 — Mailbox IPI per-CPU dan pengiriman SGI

## Tujuan

Menyediakan fondasi komunikasi antar-CPU: pengirim menaruh pesan pada mailbox CPU tujuan, memublikasikan mailbox ke point of coherency melalui callback platform, lalu mengirim SGI GICv3 ke MPIDR tujuan.

## Implementasi

- Mailbox per-CPU berukuran dan beralignment satu cache line (64 byte).
- Mask pesan 64-bit memungkinkan beberapa jenis permintaan tertunda digabungkan.
- Jenis pesan awal: reschedule, call-function, TLB shootdown, dan CPU stop.
- Pengirim menggunakan atomic fetch-or dengan release semantics sebelum publikasi dan SGI.
- Penerima menggunakan atomic exchange dengan acquire semantics untuk mengambil seluruh pesan tertunda sekaligus.
- Kegagalan publikasi atau SGI tidak menghapus bit pending; pengirim dapat melakukan retry tanpa kehilangan pesan.
- SGI memakai transport GICv3 Phase 179 dan MPIDR mailbox CPU tujuan.

## Kontrak platform

Callback publish wajib membuat penulisan mailbox terlihat oleh CPU tujuan sebelum SGI diterbitkan. Pada sistem yang membutuhkan cache maintenance eksplisit, callback harus membersihkan cache line ke point of coherency dan menjalankan barrier yang sesuai. Implementasi ini tidak mengasumsikan semua platform cache-coherent.

Mailbox harus ditempatkan pada memori bersama yang dapat diakses kedua CPU dan tetap hidup selama komunikasi. SGI hanya memberi notifikasi; handler CPU tujuan tetap harus membaca mailbox dan memproses setiap bit pesan. Belum ada handler SGI yang terhubung ke exception router pada fase ini.

## Pengujian

Pengujian host Phase 182 memeriksa inisialisasi mailbox, urutan publikasi sebelum SGI, penggabungan beberapa bit pesan, konsumsi atomik, retensi pesan saat publikasi/transport gagal, dan penolakan ID pesan/SGI tidak valid.

Workflow ARM64 IRQ/exception scheduler menjalankan uji host serta memasukkan ipi.c ke cross-compile AArch64.

## Batasan

- Belum ada handler SGI yang mengambil mailbox dari konteks per-CPU dan menjalankan callback reschedule/call-function/TLB shootdown.
- Belum ada inisialisasi GICR dan enable SGI per CPU yang terhubung ke boot CPU sekunder.
- Belum ada integrasi mailbox ke scheduler SMP, shootdown page table, atau penghentian CPU.
- Belum ada pembuktian QEMU multi-core end-to-end atau pengujian perangkat fisik.

Phase 182 membangun jalur pengiriman/penerimaan mailbox yang dapat diuji, bukan klaim bahwa SMP telah berfungsi penuh.