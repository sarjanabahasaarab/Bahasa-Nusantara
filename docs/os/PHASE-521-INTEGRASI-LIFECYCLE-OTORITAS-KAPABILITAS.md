# Fase 521 — Integrasi otoritas kapabilitas dengan lifecycle proses

## Implementasi
- `ProcessManager.process_create` mendaftarkan identitas generasi unik pada otoritas kapabilitas sebelum proses dikembalikan.
- Grant dan revoke diterapkan pada identitas PID + generasi, tetap mensyaratkan konteks kernel dari provider tepercaya.
- `process_exit` dan `process_terminate` menutup generasi dan menghapus seluruh grant sebelum status proses diubah.
- Pemeriksaan hak menggunakan pembaca otoritas, bukan registry lama yang hanya mengindeks PID.
- Jika pendaftaran generasi gagal, proses tidak dipublikasikan dan pembuatan gagal secara tertutup.

## Validasi
Jalankan `npm run test:native-process-lifecycle-capability-authority-v1`.

## Batasan
Ini mengintegrasikan model runtime TypeScript ke ProcessManager. Belum merupakan perlindungan memori kernel, syscall Ring 0, atau kredensial proses yang dikeluarkan scheduler native. Provider identitas aktif tetap harus berasal dari jalur kernel tepercaya; handle kontrol otoritas tidak boleh diekspos ke renderer/aplikasi. PID proses yang sudah disimpan di tabel ProcessManager belum direcycle.
