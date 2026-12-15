# Phase 11 — Thread Kernel dan Manajemen Eksekusi

## Isi fase
- Deskriptor proses dan thread dengan PID/TID simulasi.
- Hubungan satu proses dengan banyak thread.
- Status thread siap, berjalan, terblokir, dan selesai.
- Thread kernel/pengguna sebagai mode eksekusi metadata.
- Konteks CPU x86_64 dan aarch64 berdasarkan kontrak Fase 4.
- Snapshot metadata register dan validasi stack alignment.
- Integrasi scheduler Fase 10 dan logger Fase 8.
- Pemeriksaan konsistensi proses, thread, dan scheduler.

## Menjalankan
Memerlukan Node.js 22 atau lebih baru.

```sh
node os-mandiri/fase-11-thread-kernel/src/utama.js
node --test os-mandiri/fase-11-thread-kernel/test/thread.test.js
```

## Batas implementasi
Deskriptor PID/TID dan konteks masih dimodelkan di ruang pengguna. Belum ada thread kernel native, syscall, allocator stack fisik, page table aktif, register save/restore assembly, context switch hardware, interrupt-driven scheduling, atau uji SMP nyata. Mode kernel/pengguna adalah metadata, bukan perpindahan privilege CPU.
