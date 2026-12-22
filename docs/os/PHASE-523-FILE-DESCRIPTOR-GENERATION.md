# Fase 523 — Pengikatan descriptor ke generasi proses

## Perubahan
- `ProcessManager` menyediakan pembacaan token generasi dan validasi bahwa PID masih menunjuk proses aktif yang sama.
- `CapabilityAwareVfs` menyimpan token generasi pada setiap descriptor yang dibuka.
- Operasi read, write, seek, dan close memvalidasi token generasi; descriptor dari generasi lama ditolak.
- Hook terminasi proses tetap menutup seluruh handle VFS dan menghapus tabel descriptor.
- Menambahkan uji regresi untuk pembukaan, pemakaian, pencabutan, dan pembersihan descriptor saat proses keluar.

## Validasi
Jalankan `npm run test:file-descriptor-generation-v1`.

## Batasan
Implementasi ini mengamankan adapter VFS pada runtime TypeScript. Jalur syscall hardware/native dan descriptor table Ring 0 yang terintegrasi dengan VFS native belum tersedia; ini belum boleh dianggap sebagai batas keamanan kernel pada perangkat fisik.
