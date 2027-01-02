# Fase 839 — Validasi rentang status adapter syscall

## Temuan
Validasi sebelumnya hanya menolak nilai enum di atas `NUS_X86_64_SYSCALL_C_ADAPTER_BRIDGE_FAILURE`. Pada implementasi C dengan enum bertanda, nilai negatif hasil cast dapat lolos dari pemeriksaan tersebut dan dipublikasikan sebagai status adapter.

## Perbaikan
Fungsi `nus_x86_64_syscall_packet_slot_complete` kini memeriksa batas bawah dan batas atas status adapter sebelum mengubah slot.

## Regresi
Tes mengirim nilai `(nus_x86_64_syscall_c_adapter_status)-1` ketika slot berada pada fase `IN_FLIGHT`. Tes memastikan fungsi mengembalikan `INVALID_STATE` dan mempertahankan fase serta status adapter sebelumnya.

## Validasi
Jalankan `sh pengujian/os/uji_x86_64_syscall_packet_slot_fase721.sh`. Belum ada klaim tes lokal berhasil; tunggu hasil CI pada PR.

## Batasan
Perbaikan memvalidasi nilai enum pada state machine C. Ini tidak mengubah model concurrency slot atau integrasi hardware syscall.
