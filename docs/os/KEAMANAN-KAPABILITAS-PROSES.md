# Kapabilitas Proses NUSANTARA OS

## Tujuan

Menyediakan kebijakan kapabilitas runtime dengan cakupan jalur, lalu menghubungkannya ke pemeriksa izin dispatcher shell.

## Model saat ini

- Setiap proses baru tidak menerima kapabilitas secara otomatis.
- Kapabilitas dibatasi menurut jenis operasi dan cakupan direktori.
- Pencocokan cakupan memakai batas segmen jalur; `/data` tidak memberi akses ke `/database`.
- Jalur relatif, backslash, NUL, dan traversal yang keluar dari akar ditolak.
- Hanya konteks proses kernel yang dapat memberi atau mencabut kapabilitas.
- Identitas proses aktif harus berasal dari provider tepercaya yang dipasang saat membuat `ProcessManager`. Jika provider tidak tersedia atau mengembalikan `null`, pemberian dan pencabutan ditolak.
- Proses zombie/terminated tidak dapat menggunakan atau menerima kapabilitas.

## Integrasi shell

Gunakan `buatPemeriksaIzinShellDariProses(processManager, pid)` sebagai callback `izinkan` pada `ShellDispatcherOptions`. Pemetaan operasi shell ke kapabilitas berada di dispatcher sehingga kebijakan tetap konsisten.

## Batas keamanan yang belum selesai

Ini masih model kebijakan runtime TypeScript. Provider identitas proses harus dihubungkan ke scheduler/context switch/kernel syscall yang tepercaya. Jangan mengambil PID dari argumen yang dikendalikan aplikasi atau dari teks shell. Sampai integrasi itu selesai, mekanisme ini bukan boundary keamanan kernel dan tidak boleh dipakai untuk mengklaim isolasi proses native. Penegakan akhir harus berada pada jalur syscall/VFS kernel, bukan hanya callback shell.
