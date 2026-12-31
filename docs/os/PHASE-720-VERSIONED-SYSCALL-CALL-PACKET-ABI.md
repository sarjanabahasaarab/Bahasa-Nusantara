# Fase 720 — Versioned syscall call-packet ABI

## Kontrak
- RDI menunjuk packet kernel-owned, ber-alignment minimal 8 byte.
- Magic `NUS_X86_64_SYSCALL_C_PACKET_MAGIC`, ABI version 1, ukuran tepat 136 byte, dan reserved=0 wajib cocok.
- Payload dimulai pada offset 32; pointer hasil berada pada offset 128.
- Packet harus tetap hidup dan tidak berubah selama dispatch. Caller bertanggung jawab mem-pin lifetime task, address space, CPU-local state, dan packet.
- Adapter menolak magic, versi, ukuran, reserved field, pointer wajib, atau alignment yang tidak valid sebelum memanggil bridge.

## Stack ABI
Entry shim System V AMD64 wajib menjaga RSP 16-byte aligned tepat sebelum instruksi CALL; pada entry fungsi setelah return address didorong, RSP mod 16 bernilai 8. Packet validation tidak dapat membuktikan keadaan RSP pemanggil. Karena itu fase ini mendokumentasikan prasyarat, bukan mengklaim pengujian runtime stack.

## Verifikasi dan batas
Pengujian C memeriksa layout tetap, dispatch process_id/ENOSYS, bridge failure, serta penolakan magic/version/size/reserved/pointer invalid. Assembly syscall_entry belum memanggil adapter ini. Belum ada perubahan entry machine code, GS publication, interrupt/preemption policy, atau SMP.

Jalankan `sh pengujian/os/uji_x86_64_syscall_c_adapter_fase718.sh`.
