# Phase 185 — API Scheduler per-CPU ARM64

## Tujuan

Menyediakan lapisan kepemilikan scheduler yang mengikat satu instance scheduler ke satu logical CPU dan menolak operasi melalui API per-CPU jika CPU pemanggil tidak cocok.

## Implementasi

- Menambahkan metadata ownership pada scheduler: magic, logical CPU ID, dan reserved field.
- `nusantara_os_scheduler_claim_owner()` hanya mengizinkan satu klaim selama lifecycle instance scheduler. Klaim kedua ditolak.
- Menambahkan `nusantara_arm64_scheduler_local_t` yang mengikat scheduler, struktur per-CPU, dan logical CPU ID.
- API operasi add, schedule, tick, block, unblock, terminate, dan release-terminated memvalidasi CPU aktif serta slot `percpu.irq_scheduler`.
- Menolak akses lintas CPU dengan status `WRONG_CPU`.
- Menambahkan host test dua CPU yang membuktikan dua instance scheduler tidak berbagi current task/run queue dan satu instance tidak dapat diklaim dua CPU.
- Menambahkan workflow CI khusus host test dan compile freestanding AArch64.

## Urutan penggunaan

1. Inisialisasi instance scheduler yang masih belum diklaim dengan `nusantara_os_scheduler_init()`.
2. Siapkan struktur per-CPU dengan `nusantara_arm64_percpu_prepare()`.
3. Siapkan scheduler lokal melalui `nusantara_arm64_scheduler_local_prepare()`.
4. Ikat pointer scheduler-local ke slot `irq_scheduler` saat `nusantara_arm64_percpu_bind()`.
5. Tandai struktur per-CPU READY.
6. Pasang CPU aktif melalui `nusantara_arm64_percpu_set_current()` sebelum menggunakan wrapper scheduler-local.
7. Gunakan API `nusantara_arm64_scheduler_local_*` untuk operasi pada scheduler CPU tersebut.

## Kompatibilitas dan batasan

API scheduler lama tetap tersedia untuk kompatibilitas single-core dan pengujian legacy. Setelah sebuah scheduler diklaim, jalur SMP wajib menggunakan wrapper scheduler-local; pemanggilan langsung API lama tidak otomatis memeriksa CPU pemanggil. Integrasi IRQ runtime ke wrapper scheduler-local menjadi pekerjaan fase berikutnya. Phase ini belum mengaktifkan SMP, belum menambahkan remote-wakeup queue, dan belum membuktikan QEMU multi-core.

## Gerbang validasi

- Host compile dengan C11, `-Wall -Wextra -Werror -pedantic`.
- Test isolasi CPU0/CPU1 dan penolakan akses lintas CPU.
- Compile freestanding `aarch64-none-elf`.
- Seluruh workflow lama tetap menjadi gerbang regresi.
