# Fase 722 — Dispatch C melalui slot paket syscall

## Implementasi
Fungsi `nus_x86_64_syscall_packet_slot_dispatch` mengorkestrasi jalur sinkron:
1. Validasi dan salin packet ABI versi 1 ke slot kernel-owned.
2. Panggil C adapter menggunakan salinan di slot (bukan packet pemanggil).
3. Catat status adapter dengan generation yang sama.
4. Retire slot dan bersihkan salinan packet sebelum kembali.

Pengujian adapter yang sudah memiliki fixture process manager, scheduler, task, CPU-local, dan GS ABI kini menjalankan PROCESS_ID dan ENOSYS melalui jalur slot ini. Hasil syscall tetap ditulis ke output result yang ditunjuk packet.

## Batas integrasi
Ini menghubungkan slot dengan adapter pada jalur C sinkron yang diuji host. Ini **belum** mengubah instruksi `syscall_entry`/IA32_LSTAR di bootstrap encoder dan belum memanggil fungsi C dari assembly. Belum ada alokasi slot pada GS CPU-local, per-CPU publication, preemption disable, interrupt/re-entry exclusion, AP startup, atau SMP runtime validation. Caller tetap wajib memastikan serialisasi dan lifetime seluruh dependency selama pemanggilan.
