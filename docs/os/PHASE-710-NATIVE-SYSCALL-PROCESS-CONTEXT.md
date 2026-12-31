# Fase 710 — Native x86_64 Syscall Process Context

## Tujuan
Menyediakan resolver konteks proses untuk jalur syscall native berdasarkan task yang sedang berjalan, bukan PID atau PML4 yang dikirim oleh userland.

## Implementasi
- Memastikan pointer task adalah objek task terdaftar milik scheduler.
- Memastikan task berada pada status RUNNING.
- Mencari tepat satu proses yang terikat pada scheduler task ID tersebut.
- Memastikan proses juga berstatus RUNNING.
- Mengembalikan PID, task ID, jenis proses, dan root PML4 yang telah diperiksa alignment serta batas alamat fisiknya.
- Menolak task yang tidak terdaftar, tidak berjalan, tidak memiliki proses, memiliki ikatan ambigu, atau memiliki root address-space tidak valid.

## Kontrak concurrency
Caller wajib menjalankan resolver pada CPU pemilik scheduler dan menserialisasi perubahan scheduler/process table selama pemanggilan. Fungsi ini tidak membuat lock, tidak menyimpan pointer, tidak mengganti CR3, dan tidak memperpanjang lifetime proses atau address space.

## Batasan yang belum ditutup
Fase ini belum menjadi entry/dispatcher syscall lengkap. Belum ada pembacaan register ABI, tabel nomor syscall, validasi argumen syscall, copyin/copyout otomatis, return ke user mode, atau context switch. Integrasi berikutnya harus memakai hasil resolver sebagai sumber PID dan PML4 untuk copy user-memory Fase 709, lalu menghubungkannya dengan ABI register yang benar-benar dihasilkan bootstrap.

## Pengujian
Fixture host menguji resolusi normal, argumen invalid, task yang tidak terdaftar, proses yang tidak RUNNING, ikatan task ambigu, dan root PML4 invalid. Fixture host tidak membuktikan SYSCALL/SYSRETQ atau eksekusi Ring 3 pada CPU/QEMU.
