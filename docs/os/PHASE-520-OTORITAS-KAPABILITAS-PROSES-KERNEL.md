# Fase 520 — Otoritas Kapabilitas Proses Kernel v1

## Perubahan
- Memisahkan kontrol kernel (daftar proses, grant, revoke, terminasi) dari API pembaca kapabilitas.
- Setiap grant terikat pada pasangan PID + generasi proses.
- PID tidak dapat didaftarkan dua kali saat generasi sebelumnya masih aktif.
- Terminasi proses langsung menghapus semua grant dan melepaskan PID.
- Pemakaian ulang PID menghasilkan generasi baru tanpa mewarisi hak lama.
- Pemeriksaan cakupan resource menggunakan batas segmen path; traversal di luar root ditolak.
- API pembaca tidak menyediakan operasi grant/revoke.

## Batas keamanan
Factory ini adalah model otoritas kernel/runtime yang dapat diuji. Integrasi pemanggil kontrol dengan jalur kernel yang benar-benar terlindungi, scheduler, process lifecycle dan syscall masih diperlukan. TypeScript object boundary bukan pengganti proteksi ring 0/ring 3 atau mekanisme memori kernel. Jangan mengekspos `kontrolKernel` ke renderer atau aplikasi.

## Uji
`npm run test:native-kernel-process-capability-authority-v1`
