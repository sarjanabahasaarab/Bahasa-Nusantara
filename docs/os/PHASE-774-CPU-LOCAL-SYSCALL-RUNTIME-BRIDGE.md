# Phase 774 — CPU-local syscall runtime bridge

## Implementasi

Menambahkan `native-syscall-runtime-bridge.c/.h` sebagai jembatan antara snapshot state syscall CPU-local dan dispatcher native Phase 711. Sebelum dispatch, bridge memvalidasi magic dan fase CPU-local, menyelesaikan identitas proses dari scheduler aktif, lalu memastikan task ID dan PID pada state CPU-local sama dengan task/proses yang terdaftar. Nilai hasil dispatcher dipublikasikan melalui transisi CPU-local `IN_SYSCALL -> RETURN_READY`.

## Pengujian

Regresi Phase 711 diperluas untuk menginisialisasi CPU-local state, memulai satu syscall PROCESS_ID, memanggil bridge, memeriksa nilai balik dan fase, lalu meretire state. Script regresi mengompilasi bridge bersama dispatcher dan dependensinya.

## Batas keamanan dan runtime

Bridge mengasumsikan pemanggil berjalan pada CPU pemilik dengan preemption/migrasi dinonaktifkan dan mutasi scheduler/process/address-space diserialisasi. Bridge tidak mengakses GS_BASE, tidak menjalankan instruksi SYSCALL/SYSRET, tidak mengganti CR3, dan tidak melakukan context switch. Jalur hardware entry belum diarahkan ke bridge. Syscall PROCESS_EXIT tetap membutuhkan callback scheduler non-returning yang aman.

## Validasi

CI wajib menjalankan kompilasi freestanding, regresi dispatcher, native ELF symbol check, dan QEMU/ISO checks. Tidak ada klaim keberhasilan sampai job terkait selesai.
