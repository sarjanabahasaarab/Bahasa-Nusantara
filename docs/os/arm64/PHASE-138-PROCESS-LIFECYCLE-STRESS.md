# Phase 138 — ARM64 Process Lifecycle Stress

## Tujuan
Menguji siklus hidup proses berulang pada penghubung scheduler ARM64: attach, start, exit, pindah ke root kernel, reap, lalu penggunaan ulang slot scheduler.

## Cakupan uji
- 130 siklus proses, melewati kapasitas 64 slot task sehingga slot yang sudah di-reap harus dapat dipakai kembali.
- ID task selalu meningkat dan tidak digunakan ulang.
- Proses yang belum keluar tidak boleh di-reap.
- Address space yang sedang aktif tidak boleh dihancurkan.
- Kegagalan destroy harus mempertahankan binding dan metadata task agar reap dapat dicoba ulang.
- Reap sukses harus membersihkan binding, stack pointer tersimpan, metadata proses, registrasi address space, dan slot task.
- Active task count harus kembali nol setelah setiap siklus.

## Batasan
Kontrak ini memakai stub destroy untuk menguji perilaku integrasi dan jalur kegagalan reaper; bukan uji allocator/frame reclamation fisik. Belum membuktikan keamanan SMP, TLB shootdown, atau sinkronisasi konkurensi. Validasi ini bukan sertifikasi perangkat fisik.

## Validasi
Workflow `arm64-process-lifecycle-phase138.yml` memakai kompilasi C11 ketat (`-Wall -Wextra -Werror -pedantic`) dan menjalankan 130 siklus.
