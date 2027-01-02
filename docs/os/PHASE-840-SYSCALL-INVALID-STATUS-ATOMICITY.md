# Fase 840 — Atomicity untuk status adapter syscall tidak valid

## Cakupan
Memperluas regresi pada packet slot syscall setelah validasi rentang status diperbaiki pada Fase 839.

## Pengujian
Saat slot berada pada fase `IN_FLIGHT`, pengujian mengirim dua nilai tidak valid:
- enum negatif (`-1`);
- enum satu tingkat di atas `NUS_X86_64_SYSCALL_C_ADAPTER_BRIDGE_FAILURE`.

Untuk kedua kasus, fungsi harus mengembalikan `INVALID_STATE`. Seluruh representasi byte slot dibandingkan dengan snapshot sebelum pemanggilan untuk memastikan tidak ada perubahan state, termasuk field packet, generation, phase, dan adapter status.

## Menjalankan
```sh
sh pengujian/os/uji_x86_64_syscall_packet_slot_fase721.sh
```

## Batasan
Ini adalah pengujian unit state machine C. Pengujian ini tidak membuktikan keamanan akses konkuren, NMI/re-entry, ataupun integrasi syscall hardware ke jalur dispatcher C.
