# Komponen 04 — Proses, thread, scheduler dan CPU

## Status implementasi terverifikasi

`src/runtime/os/components/04-scheduler.[ch]` menyediakan primitive pemilihan tugas statis yang dapat diuji secara mandiri. Implementasi saat ini mengelola maksimum 64 entri, memvalidasi identitas/prioritas/status, memilih prioritas tertinggi, dan menerapkan round-robin untuk prioritas yang sama.

API lifecycle:
- `nus_sched_add`: menambahkan ID unik dengan prioritas 0–31.
- `nus_sched_remove`: menghapus tugas dan mempertahankan posisi cursor siklik.
- `nus_sched_set_priority`: mengubah prioritas tugas yang terdaftar.
- `nus_sched_set_runnable`: menandai tugas runnable/non-runnable.
- `nus_sched_validate`: memeriksa kapasitas, cursor, ID unik, prioritas, dan flag runnable.
- `nus_sched_next`: memilih tugas runnable dengan prioritas tertinggi; urutan cyclic memecah seri.

Semua fungsi mengembalikan status eksplisit. Operasi menolak state scheduler yang rusak sebelum memodifikasinya. API ini bukan scheduler preemptive dan belum melakukan context switch CPU.

## Batas yang belum selesai

Komponen ini **belum dapat disebut subsistem proses/thread lengkap**. Masih diperlukan:
- struktur process/thread dan lifecycle create/exit/wait;
- alokasi serta penjagaan stack kernel per task;
- penyimpanan/pemulihan register dan context switch assembly per arsitektur;
- timer interrupt dan preemption;
- sinkronisasi SMP, affinity, dan pengendalian race;
- prioritas dinamis/aging untuk mitigasi starvation;
- address-space isolation, syscall validation, dan integrasi IPC/capability.

## Pengujian

- `pengujian/os/uji_20_komponen_native.c`: kontrak scheduler dasar dan guard kapasitas/state.
- `pengujian/os/uji_scheduler_lifecycle_native.c`: add/remove, cursor saat penghapusan, perubahan prioritas, runnable state, not-found, dan state korup.
- `pengujian/os/uji_20_komponen_native.sh`: mengompilasi dedicated test dengan C11, `-Wall -Wextra -Werror -pedantic`.

## Kriteria penerimaan subsistem penuh

PID/TID reuse aman; context switch menjaga konteks; proses terisolasi; syscall divalidasi; starvation dan race diuji; timer/preemption berjalan pada QEMU; dan dukungan perangkat keras dibuktikan pada platform yang disebutkan.

## Riwayat

- PR #1209: primitive scheduler awal.
- PR lanjutan: cyclic round-robin.
- Perubahan lifecycle ini menambahkan remove, set-priority, invariant validation, serta dedicated regression suite. Belum mengklaim context switch atau kesiapan produksi.
