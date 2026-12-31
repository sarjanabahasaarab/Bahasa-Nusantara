# Fase 715 — C-side GS Syscall Dispatch Bridge

## Implementasi
Bridge ini menghubungkan ABI GS CPU-local Fase 714 dan state machine Fase 713
dengan resolver konteks proses dan dispatcher C Fase 711. Alur: validasi ABI,
validasi task/state, resolve PID, mulai transaksi CPU-local, dispatch syscall,
lalu publikasikan nilai balik ke state RETURN_READY.

## Kontrak pemanggil
Pemanggil wajib berjalan pada CPU pemilik ABI, menonaktifkan migrasi/preemption
selama transaksi, menerapkan kebijakan interrupt yang aman, dan menyerialisasi
scheduler, process table, serta lifetime address-space. Resolver dan dispatcher
memvalidasi konteks secara terpisah; karena itu tidak boleh ada mutasi scheduler
atau proses di antara keduanya. Address-space lifetime tetap dijaga oleh
callback paged user-copy.

## Batasan
Ini adalah bridge C yang dapat diuji secara host. Belum dipanggil dari
`syscall_entry`, belum membaca GS melalui instruksi, belum melakukan
SWAPGS/WRMSR, dan belum mengimplementasikan exit handoff non-returning.
Jangan mengaktifkan dari assembly sebelum kontrak stack, register preservation,
interrupt nesting, dan context-switch ownership diaudit.

## Pengujian
Workflow mengompilasi bridge bersama proses, scheduler, resolver, user-copy,
dispatcher dan fixture. Tes memastikan syscall ID melewati bridge, state
bertransisi ke RETURN_READY, dan hasil tersedia untuk frame assembly.
