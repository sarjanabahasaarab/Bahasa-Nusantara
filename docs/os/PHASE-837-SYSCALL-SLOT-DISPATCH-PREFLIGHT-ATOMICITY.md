# Fase 837 — Atomicitas preflight dispatch slot syscall

## Cakupan
Tes host-side pada `uji_x86_64_syscall_packet_slot_fase721.c` sekarang memanggil API dispatch sinkron dengan packet yang sengaja dibuat tidak valid (`reserved != 0`).

## Invarian yang dikunci
- Dispatch mengembalikan `NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_ARGUMENT`.
- Slot tetap berada pada fase `IDLE`.
- Generation tidak bertambah ketika validasi packet gagal.
- Nilai sentinel pada `adapter_status_out` tidak berubah karena adapter belum dipanggil.

## Validasi dan batasan
Tes dijalankan melalui skrip yang sudah ada: `sh pengujian/os/uji_x86_64_syscall_packet_slot_fase721.sh`. Perubahan ini menambah pemeriksaan pada fixture fase 721 dan tidak mengubah kode kernel produksi. Tes host-side ini tidak membuktikan serialisasi SMP, proteksi terhadap NMI/interrupt, ataupun integrasi slot dengan assembly syscall entry.
