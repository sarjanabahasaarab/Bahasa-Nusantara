# Phase 184 — Audit dan Rancangan Integrasi Scheduler SMP

## Status

Dokumen audit dan rancangan. **Belum mengaktifkan scheduler SMP** dan tidak menyatakan sistem multi-core siap digunakan.

## Temuan kode saat ini

Audit terhadap `src/runtime/os/scheduler/scheduler.h/.c`, `src/runtime/os/arch/arm64/irq-runtime.h/.c`, `ipi.h/.c`, dan `percpu.h` menghasilkan temuan berikut:

1. `nusantara_os_scheduler_t` menyimpan satu tabel tugas, satu indeks `current`, satu `has_current`, dan penghitung global tanpa lock atau primitive atomik. Pemanggilan mutasi bersamaan dari beberapa PE tidak aman.
2. IRQ runtime memegang pointer ke satu scheduler dan jalur timer memanggil fungsi tick/schedule secara langsung. Menggunakan instance yang sama dari beberapa CPU akan menyebabkan race pada state tugas dan indeks current.
3. State per-CPU saat ini memiliki slot `irq_scheduler`, tetapi belum ada kontrak tipe, lifecycle, atau API yang memastikan setiap CPU memiliki scheduler instance yang berbeda.
4. Mailbox IPI dan dispatch SGI telah tersedia, tetapi callback `RESCHEDULE` masih callback generik. Binding IRQ scheduler per-CPU Phase 186 tidak dengan sendirinya memproses remote wakeup atau membuktikan CPU target benar-benar melakukan reschedule setelah keluar dari exception.
5. Operasi `block`, `unblock`, `terminate`, dan `release_terminated` belum memiliki protokol kepemilikan lintas-CPU atau pencegahan task yang sedang berjalan di CPU lain untuk dibebaskan.

## Keputusan arsitektur

### 1. Kepemilikan scheduler

Gunakan **per-CPU run queue** sebagai model awal SMP:

- Setiap CPU memiliki satu scheduler instance dan satu current-task slot yang hanya dimutasi oleh CPU pemiliknya.
- Timer tick dan local reschedule hanya menyentuh scheduler lokal.
- Task yang sedang berjalan tidak boleh dimutasi langsung dari CPU lain.
- `percpu.irq_scheduler` harus menunjuk ke runtime/scheduler CPU-local yang tervalidasi dan hidup selama CPU tersebut aktif.

Model ini menghindari satu global scheduler lock pada jalur timer yang sangat sering dipanggil. Global run queue atau work-stealing dapat ditambahkan kemudian setelah protokol lock dan pengukuran contention tersedia.

### 2. Remote wakeup dan migrasi

CPU lain yang ingin membangunkan task harus mengirim permintaan melalui kanal remote-wakeup yang memiliki sinkronisasi eksplisit:

1. Alokasikan atau reservasi request dari pool yang aman untuk konteks pemanggil.
2. Publikasikan request ke antrean remote CPU tujuan dengan release semantics.
3. Kirim IPI RESCHEDULE hanya setelah publikasi berhasil.
4. CPU tujuan mengambil request dengan acquire semantics, memvalidasi lifecycle task, lalu memasukkannya ke run queue lokal.
5. Jika pengiriman SGI gagal, request tetap tercatat dan harus dapat dicoba ulang tanpa duplikasi.

Jangan memindahkan task yang sedang RUNNING secara langsung. Migrasi hanya boleh dilakukan melalui protokol stop/preempt yang memastikan task tidak sedang dieksekusi pada CPU sumber.

### 3. Penguncian dan urutan lock

- Hindari lock pada callback SGI yang berjalan dalam konteks interrupt bila operasi dapat ditunda.
- Callback IPI hanya melakukan pekerjaan bounded: mengambil mailbox, menandai kebutuhan reschedule, dan memproses request ringan.
- Perubahan run queue dilakukan pada jalur yang telah menetapkan aturan interrupt/preemption dan lock.
- Jika nantinya diperlukan dua run queue lock, urutkan penguncian berdasarkan logical CPU ID yang lebih kecil terlebih dahulu.
- Jangan pernah menunggu lock yang mungkin dimiliki task yang sedang dihentikan oleh interrupt pada CPU yang sama.

### 4. Reschedule aman

Handler SGI tidak melakukan context switch arbitrer di tengah handler. Handler menandai `need_reschedule` pada state CPU lokal. Context switch dilakukan pada titik keluar exception yang telah menyimpan frame lengkap dan memiliki kontrak pemulihan register yang jelas.

### 5. Lifecycle task

Sebelum task dapat dilepas:

- task harus tidak lagi RUNNING pada CPU mana pun;
- semua remote-wakeup request dan callback yang merujuk task harus selesai atau dibatalkan;
- stack dan architecture context tidak boleh direklamasi sebelum tidak ada CPU yang menggunakannya;
- penghentian CPU dan task harus memakai acknowledgment/generation agar ID atau pointer lama tidak dipakai ulang secara keliru.

## Tahapan implementasi dan urutan yang diperbarui

Urutan berikut diselaraskan dengan implementasi yang benar-benar masuk ke repository. Nomor fase setelah 185 diperluas agar pekerjaan yang sudah dilakukan tidak disalahartikan sebagai implementasi remote wakeup atau SMP end-to-end.

| Tahap | Pekerjaan | Kriteria selesai |
|---|---|---|
| 185 | API scheduler per-CPU dan validasi ownership | Dua instance scheduler independen tidak berbagi current/run queue |
| 186 | Binding timer IRQ ke scheduler lokal CPU dan fail-closed legacy fallback | Timer tick divalidasi melalui scheduler lokal; host dan AArch64 compile lulus |
| 187 | Isolasi konteks IRQ/syscall per-CPU dan kontrak publikasi dispatcher | Router context harus identik dengan slot CPU-local; SVC CPU0/CPU1 terisolasi |
| 188 | Remote wakeup queue dan IPI reschedule request | Publikasi, retry, duplikasi, dan kegagalan diuji |
| 189 | Reschedule pada exception return | CPU-local return hook memilih frame tersimpan setelah IRQ/SVC handler dan sebelum assembly restore; hook tidak melakukan ERET atau switch stack langsung |
| 190 | Task lifecycle lintas-CPU | Tidak ada use-after-free saat task dihentikan atau dipindahkan |
| 191 | QEMU SMP multi-core | Kedua CPU online, menjalankan task, dan saling mengirim IPI dengan log bukti |

## Pembaruan implementasi Phase 189

Phase 189 kini memiliki hook CPU-local pada `exception-router`: handler IRQ/SVC mengembalikan frame, lalu hook opsional dijalankan sebagai titik kebijakan C terakhir sebelum frame dikembalikan ke dispatcher umum dan assembly melakukan restore/ERET. Binding dilakukan saat setup boot sebelum CPU READY. Pengujian host memverifikasi urutan callback dan isolasi hook CPU0/CPU1. Ini belum menghubungkan hook dengan `need_reschedule`/remote-wakeup atau membuktikan pergantian task lintas CPU di QEMU.

## Gerbang validasi

Setiap tahap wajib memiliki:

- host unit test dengan mock transport dan simulasi dua CPU;
- build AArch64 dengan warning sebagai error;
- uji race/protokol publikasi bila tersedia;
- QEMU multi-core untuk klaim perilaku perangkat;
- bukti bahwa jalur single-core lama tetap lulus.

**Tidak boleh menyatakan SMP siap** hanya karena PSCI CPU_ON atau pengiriman SGI berhasil. Bukti minimum adalah CPU sekunder benar-benar online, exception routing CPU-local aktif, scheduler lokal berjalan, remote wakeup berhasil, dan task lifecycle aman.

## Batasan eksplisit

Phase 184 hanya audit dan rancangan. Belum ada run queue per-CPU, lock SMP, remote-wakeup queue, context-switch-on-IPI, CPU hotplug, atau bukti QEMU SMP end-to-end.
