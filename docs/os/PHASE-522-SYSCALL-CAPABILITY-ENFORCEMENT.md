# Fase 522 — Enforcement kapabilitas pada syscall berkas

## Perubahan
- SyscallContext membawa pemeriksa kapabilitas yang dibuat ProcessManager dari identitas PID + generasi proses aktif.
- FILE_READ mensyaratkan filesystem.read; FILE_WRITE mensyaratkan filesystem.write.
- Pemeriksaan dilakukan sebelum handler dijalankan. Kegagalan otorisasi menghasilkan K_EPERM (fail-closed).
- Closure pemeriksa terikat ke generasi saat konteks dibuat; setelah process_exit atau process_terminate, pemeriksaan otomatis gagal.
- Memperbaiki registrasi test Fase 521 yang sebelumnya dipanggil suite tetapi belum memiliki script npm bernama.

## Validasi
Jalankan: npm run test:native-syscall-capability-enforcement-v1

## Batasan
Enforcement ini berlaku pada dispatcher TypeScript ketika konteks dibuat melalui ProcessManager. Pemanggilan dispatcher tanpa pemeriksa tetap merupakan jalur unit-test/legacy dan bukan batas keamanan. Syscall hardware native x86-64/ARM64 masih perlu menghubungkan konteks scheduler CPU-local ke pemeriksa kapabilitas kernel; FILE_OPEN dan descriptor/VFS native juga belum diikat pada fase ini.