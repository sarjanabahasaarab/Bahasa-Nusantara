# Fase 713 — State Syscall CPU-local x86_64

## Implementasi
Fase ini menyediakan struktur state syscall yang dapat dialokasikan satu
instance per logical CPU, dengan transisi eksplisit:

`IDLE -> IN_SYSCALL -> RETURN_READY -> IDLE`.

State menyimpan identitas CPU, puncak stack kernel, generasi transaksi,
identitas task/proses, user RSP/RIP/RFLAGS, nomor syscall, dua argumen, dan
nilai balik. API menolak entry bersarang, penyelesaian ganda, retire di state
yang salah, alamat user non-canonical/bawah null guard, serta stack kernel
non-canonical atau tidak selaras 16-byte.

## Kepemilikan dan sinkronisasi
Struktur harus dimiliki tepat satu logical CPU. Pemanggil wajib menonaktifkan
preemption dan migrasi selama transaksi, dan menerapkan kebijakan interrupt
yang benar untuk jalur entry. API ini tidak memakai lock internal, tidak
mengatur MSR GS_BASE, tidak mengalokasikan stack, tidak melakukan context
switch, dan tidak membuktikan bahwa dua instance ditempatkan pada memori
terpisah. Bring-up CPU harus mengalokasikan dan memublikasikan tiap instance
sebelum CPU menerima entry user.

## Batas integrasi
Fase 713 belum mengganti `GS:[0]` / `GS:[8]` dalam bootstrap encoder, belum
menghubungkan dispatcher C Fase 711 ke `syscall_entry`, dan belum menjadikan
jalur x86_64 aman SMP. Ini adalah kontrak data dan state machine yang dapat
diuji; integrasi assembly/MSR serta validasi QEMU menjadi gerbang terpisah.

## Pengujian
Jalankan `sh pengujian/os/uji_x86_64_syscall_cpu_local_fase713.sh`.
Tes mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan memeriksa
isolasi dua instance, validasi alamat/stack, transisi state, entry bersarang,
dan overflow generasi.
