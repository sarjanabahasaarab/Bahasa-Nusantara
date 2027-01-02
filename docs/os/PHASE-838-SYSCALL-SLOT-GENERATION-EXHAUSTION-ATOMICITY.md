# Fase 838 — Atomicitas saat generation slot syscall habis

## Perubahan
Tes lifecycle packet slot menambahkan kasus ketika `slot.generation` mencapai `UINT64_MAX`. Packet tetap valid secara struktural, sehingga jalur yang diuji adalah pemeriksaan exhaustion, bukan malformed-packet preflight.

## Invarian
- `prepare` mengembalikan `NUS_X86_64_SYSCALL_PACKET_SLOT_GENERATION_EXHAUSTED`.
- Fase slot tetap `IDLE`.
- Generation tetap `UINT64_MAX` dan tidak wrap ke nol.
- Sentinel `generation_out` tidak berubah.

## Validasi
Gunakan skrip host-side yang sudah ada: `sh pengujian/os/uji_x86_64_syscall_packet_slot_fase721.sh`. Tes belum dijalankan lokal dalam sesi ini; hasil CI perlu diperiksa setelah PR dibuat.

## Batasan
Ini adalah pengujian state machine pada host, bukan bukti concurrency safety atau integrasi hardware syscall.
