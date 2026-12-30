# Fase 706 — Jembatan Pengecualian Native x86_64

Fase ini menghubungkan simbol C yang dipanggil oleh ISR assembly Fase 701
dengan dispatcher Fase 702 melalui resolver CPU-local.

## Kontrak
- Platform memasang callback tepat satu kali pada inisialisasi BSP, sebelum
  IDT diaktifkan dan sebelum AP dimulai.
- Resolver wajib mengembalikan dispatcher milik CPU yang sedang berjalan.
  Dispatcher tidak boleh berupa state bersama yang dimutasi lintas CPU.
- Callback fatal wajib menghentikan CPU dan tidak boleh kembali.
- Frame yang tidak valid, dispatcher yang tidak tersedia, dan hasil selain
  HANDLED diarahkan ke jalur fatal (fail-closed).

## Batasan yang belum diselesaikan
Fase ini menyediakan jembatan dan kontrak CPU-local, bukan implementasi
GS-base/per-CPU storage tertentu. Platform tetap harus mengikat resolver ke
mekanisme CPU-local yang benar, menginisialisasi dispatcher setiap CPU,
menyediakan callback penghentian kernel, dan mengatur lifecycle AP.
Penanganan fault proses pengguna yang benar juga membutuhkan integrasi
scheduler/context-switch; callback yang menyatakan proses selesai tidak
dengan sendirinya membuktikan perpindahan konteks.

## Pengujian
Fixture host menguji pemasangan satu kali, resolusi dispatcher, dispatch fault
pengguna, dan jalur fatal. Ini bukan bukti pengiriman exception perangkat
keras atau boot QEMU.
