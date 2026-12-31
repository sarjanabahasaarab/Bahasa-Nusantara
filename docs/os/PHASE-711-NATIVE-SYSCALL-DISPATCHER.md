# Fase 711 — Native x86_64 Syscall Dispatcher

## Kontrak ABI
- RAX: nomor syscall.
- RDI: argumen pertama.
- RSI: argumen kedua.
- Return: nilai di RAX.

Nomor yang saat ini didukung bootstrap:
- 1 — process_exit(exit_code)
- 2 — process_id()
- 6 — console_write(user_buffer, length)

## Integrasi
- PID dan PML4 diambil dari process manager dan scheduler melalui Fase 710.
- console_write memakai validasi page-table dan copyin fault-safe dari Fase 709.
- Buffer dipindahkan dalam potongan 128 byte ke buffer kernel sebelum callback konsol.
- Panjang dibatasi 4096 byte.
- Syscall tak dikenal mengembalikan -ENOSYS.
- Copy buffer gagal mengembalikan -EFAULT; callback konsol gagal mengembalikan -EIO.
- process_exit diteruskan ke callback platform yang wajib melakukan handoff non-returning.

## Batasan
Modul C ini belum terhubung ke label syscall_entry pada bootstrap encoder. Ia tidak membaca register, tidak mengimplementasikan SYSCALL/SYSRETQ, tidak mengganti CR3, dan tidak melakukan context switch. Jika callback exit kembali, dispatcher mengembalikan kegagalan platform karena task yang keluar tidak boleh dilanjutkan.

## Pengujian
Fixture menguji process ID, console write melalui paged copy, pointer user invalid, exit handoff callback, syscall tidak dikenal, serta keseimbangan address-space guard. Host test tidak membuktikan transisi privilege CPU atau boot QEMU.
