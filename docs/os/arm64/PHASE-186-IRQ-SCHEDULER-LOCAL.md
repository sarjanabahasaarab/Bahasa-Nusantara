# Phase 186 — Integrasi IRQ timer dengan scheduler per-CPU ARM64

## Tujuan

Menghubungkan timer IRQ ke scheduler yang dimiliki CPU aktif, setelah API ownership per-CPU Phase 185 tersedia. Jalur legacy single-core tetap dapat dipakai hanya untuk scheduler yang belum memiliki ownership claim.

## Perubahan

- IRQ runtime menyediakan `nusantara_arm64_irq_runtime_bind_scheduler_local()`.
- Binding hanya diterima jika scheduler-local menunjuk scheduler yang sama dengan runtime dan valid pada CPU aktif.
- Timer IRQ menggunakan `nusantara_arm64_scheduler_local_tick()` saat binding tersedia.
- Jika scheduler telah memiliki ownership marker tetapi binding lokal belum tersedia, runtime menolak tick melalui API legacy dan mengembalikan `SCHEDULER_ERROR`.
- Marker ownership yang rusak juga memblokir fallback (fail-closed).
- Exception scheduler tidak melanjutkan pemulihan frame jika terjadi kesalahan ownership.

## Urutan binding

1. Inisialisasi scheduler dan objek scheduler-local.
2. Klaim ownership scheduler saat setup boot yang diserialisasi, sebelum CPU pemilik di-online-kan.
3. Bind struktur per-CPU dan tandai CPU READY.
4. Jadikan CPU tersebut current pada PE yang memasang binding.
5. Inisialisasi IRQ runtime lalu panggil `nusantara_arm64_irq_runtime_bind_scheduler_local()`.
6. Baru aktifkan timer dan interrupt.

Satu runtime harus terikat pada scheduler-local CPU yang sama. Klaim ownership belum atomik untuk perebutan serentak antar-CPU; operasi klaim tetap prasyarat setup boot yang diserialisasi.

## Validasi

Workflow Phase 186 menjalankan host contract test untuk menolak scheduler claimed yang tidak terikat dan compile freestanding AArch64 dengan warning-as-error. Perbaikan build lanjutan memastikan seluruh image/test yang meng-link IRQ runtime juga menyertakan `scheduler-local.c` dan `percpu.c`.

## Batasan

Phase 186 bukan bukti SMP end-to-end. Belum ada klaim secondary CPU benar-benar online, remote wakeup, reschedule lintas CPU, task migration, atau QEMU multi-core pass.
