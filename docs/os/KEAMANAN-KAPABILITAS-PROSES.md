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

Gunakan `buatPemeriksaIzinShellDariProses(processManager)` sebagai callback `izinkan` pada `ShellDispatcherOptions`. Identitas tidak diberikan oleh pemanggil, tetapi dibaca dari konteks proses aktif. Pemetaan operasi shell ke kapabilitas berada di dispatcher sehingga kebijakan tetap konsisten.

## Batas keamanan yang belum selesai

Ini masih model kebijakan runtime TypeScript. Provider identitas proses harus dihubungkan ke scheduler/context switch/kernel syscall yang tepercaya. Jangan mengambil PID dari argumen yang dikendalikan aplikasi atau dari teks shell. Sampai integrasi itu selesai, mekanisme ini bukan boundary keamanan kernel dan tidak boleh dipakai untuk mengklaim isolasi proses native. Penegakan akhir harus berada pada jalur syscall/VFS kernel, bukan hanya callback shell.

## Integrasi identitas scheduler (runtime TypeScript)

Adapter `buatPenyediaPidAktifDariScheduler` membaca PID dari thread yang sedang berstatus RUNNING pada `KernelScheduler`. Pemeriksa shell tidak lagi menerima PID dari pemanggil; ia memakai `has_current_capability`, yang membaca identitas dari provider. API singleton `ProcessManager.getInstance()` tetap fail-closed tanpa provider yang dipasang oleh composition root.

API pembuatan proses biasa menolak permintaan `isKernelProcess=true`; proses kernel hanya dibuat oleh bootstrap internal. Terminasi proses juga menandai seluruh thread dengan `ThreadState.TERMINATED`.

**Batas penting:** `KernelScheduler` ini adalah scheduler runtime TypeScript, bukan pembuktian bahwa PID telah terikat pada register CPU atau context switch native. Kernel produksi harus mengganti provider dengan accessor CPU-local yang hanya dapat dipanggil pada jalur kernel tepercaya. Jangan menganggap adapter TypeScript ini sebagai isolasi keamanan native.


## Jembatan manifest NAS ke kapabilitas proses

Modul `berikanKapabilitasProsesNAS` memetakan izin `berkas-baca` dan `berkas-tulis` ke `filesystem.read`, `filesystem.write`, `filesystem.create`, dan `filesystem.traverse` dengan cakupan akar direktori aplikasi. Pemberian hak tetap melalui `ProcessManager.grant_capability`, sehingga hanya konteks kernel aktif dari provider tepercaya yang dapat melakukannya.

Izin `jaringan`, `kamera`, `mikrofon`, `lokasi`, dan `notifikasi` ditolak secara fail-closed oleh jembatan ini sampai adapter dan syscall masing-masing benar-benar tersedia. Jika satu grant gagal, grant yang baru dibuat oleh pemanggilan tersebut dibatalkan. Terminasi proses menghapus seluruh grant melalui lifecycle ProcessManager.

**Batas:** jembatan ini mengintegrasikan kebijakan NAS dengan registry VFS runtime TypeScript. Ini belum menjadi sandbox kernel native, tidak menghubungkan interpreter NAS ke syscall VFS secara otomatis, dan tidak mengaktifkan akses jaringan/perangkat.
