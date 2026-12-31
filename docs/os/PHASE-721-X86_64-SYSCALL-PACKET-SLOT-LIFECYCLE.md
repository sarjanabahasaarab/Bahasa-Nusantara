# Fase 721 — Siklus hidup slot paket syscall per-CPU

## Tujuan
Menyediakan penyimpanan paket kernel-owned yang memiliki siklus hidup eksplisit sehingga packet tidak dipakai ulang ketika dispatch masih berlangsung. Slot menyimpan salinan struktur packet, bukan salinan objek yang ditunjuk packet.

## State machine
`IDLE → IN_FLIGHT → COMPLETED → IDLE`.
- `prepare`: hanya dari IDLE, validasi ABI packet, salin packet, naikkan generation.
- `complete`: hanya dari IN_FLIGHT dan generation yang sama; catat status adapter.
- `retire`: hanya dari COMPLETED dan generation yang sama; bersihkan salinan packet.
- Generation stale ditolak; generation tidak boleh wrap.

## Batas keselamatan
Slot adalah objek milik satu CPU. API ini **bukan lock atomik** dan tidak menonaktifkan preemption, migrasi, atau interrupt. Pemanggil wajib menserialisasi akses serta mempertahankan masa hidup seluruh pointer dependency (ABI, manager, scheduler, task, copy/platform ops, result) sampai retire berhasil. Slot belum terhubung ke assembly syscall entry, GS_BASE, scheduler, atau context switch. Tidak ada klaim SMP-safe atau runtime pinning.

## Pengujian
`sh pengujian/os/uji_x86_64_syscall_packet_slot_fase721.sh` menguji transisi legal, penolakan re-entry, generation stale, retire prematur, double-complete, double-retire, dan packet malformed.
