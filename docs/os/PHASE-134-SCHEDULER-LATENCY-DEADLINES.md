# Phase 134 — Scheduler Dispatch Latency and Deadlines

## Tujuan
Mengukur berapa lama task berada dalam status READY sebelum memperoleh CPU, lalu mendeteksi pelanggaran batas waktu dispatch yang dikonfigurasi.

## Metrik per task
- `ready_since_tick`: tick scheduler ketika task mulai READY pada siklus runnable saat ini.
- `last_dispatch_latency_ticks`: selisih tick saat dispatch terakhir dengan tick mulai READY.
- `max_dispatch_latency_ticks`: latensi dispatch tertinggi yang pernah tercatat.
- `deadline_misses`: jumlah saturasi aman dari siklus dispatch yang melewati batas.
- `dispatch_deadline_ticks`: batas READY-ke-dispatch; nilai nol menonaktifkan pemeriksaan.

## API
`nusantara_os_scheduler_set_dispatch_deadline(scheduler, task_id, ticks)` mengatur batas latensi READY-ke-dispatch. Deadline dianggap terlewati hanya jika latensi aktual lebih besar daripada batas; nilai yang sama persis masih memenuhi deadline.

Setiap task baru mulai menghitung latensi ketika ditambahkan. Task yang dibangunkan dari BLOCKED memulai jendela deadline baru. Task yang dipreempt dan kembali READY memulai jendela tunggu baru pada tick preemption.

## Batasan
Ini adalah deadline untuk memperoleh giliran CPU pertama setelah READY, bukan deadline penyelesaian pekerjaan atau jaminan real-time. Pengukuran memakai tick scheduler, bukan nanodetik atau jam perangkat keras. Sistem belum menyediakan periodic release, deadline completion, atau admission control.

## Validasi
Workflow Phase 134 menggunakan kompilasi C11 ketat (`-Wall -Wextra -Werror -pedantic`) dan menguji:
- latensi tepat pada batas deadline tidak dihitung terlambat;
- latensi di atas batas menambah penghitung deadline miss;
- unblock memulai jendela deadline baru;
- deadline nol menonaktifkan deteksi;
- argumen dan task ID yang tidak valid ditolak.
