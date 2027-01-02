# Phase 814 — Fail-stop GS syscall process-exit handoff

## Temuan

Dispatcher native sudah membedakan `NUS_X86_64_SYSCALL_DISPATCH_EXIT_HANDOFF_RETURNED`
ketika callback `request_process_exit` kembali, padahal kontraknya adalah
memindahkan eksekusi keluar dari proses dan tidak kembali ke frame syscall.
Runtime bridge generik mempertahankan keadaan `IN_SYSCALL` pada kondisi ini.
Namun GS dispatch bridge sebelumnya selalu memanggil
`nus_x86_64_syscall_cpu_local_finish()`, sehingga ia dapat menerbitkan
`RETURN_READY` setelah handoff keluar proses gagal kembali.

## Perbaikan

- GS dispatch bridge kini mengembalikan status
  `NUS_X86_64_GS_BRIDGE_EXIT_HANDOFF_RETURNED` sebelum menyelesaikan CPU-local
  syscall state.
- CPU-local state tetap `IN_SYSCALL`; tidak ada return value/frame yang
  dipublikasikan untuk dipulihkan ke Ring 3.
- Kontrak header menyatakan caller wajib fail-stop dan tidak boleh
  memulihkan frame user ketika status ini diterima.
- Regresi Phase 711 diperluas untuk menjalankan jalur GS bridge dan memastikan
  callback exit yang kembali tidak mengubah state menjadi `RETURN_READY`.
- Skrip regresi sekarang menautkan implementasi GS ABI dan GS dispatch bridge.

## Batas validasi

Perubahan ini menutup jalur publikasi return yang tidak aman pada C-side GS
bridge. Ini bukan implementasi perpindahan proses yang lengkap: callback exit
tetap harus melakukan handoff non-returning yang benar, dan belum membuktikan
assembly SYSCALL entry/return, CR3 switching, atau peluncuran `/init`.
Pengujian executable harus dijalankan oleh CI; tidak ada klaim hasil build
atau boot ISO pada perubahan ini.
