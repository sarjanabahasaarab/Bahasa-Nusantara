# Fase 515 — Dispatcher IPC layanan sistem native v1

## Implementasi
- Dispatcher menerima pesan dan memvalidasi kontrak Fase 514.
- Identitas sesi dibaca dari penyedia sesi tepercaya host; bukan dari payload renderer.
- Setiap operasi diperiksa melalui kebijakan otorisasi host.
- Audit awal wajib tersimpan sebelum operasi dijalankan; kegagalan audit menghentikan operasi.
- Penolakan, keberhasilan, kegagalan, dan timeout dicatat ke audit.
- Permintaan memiliki batas waktu dan AbortSignal agar eksekutor dapat menghentikan pekerjaan.

## Kontrak host yang wajib dipenuhi
1. `bacaSesiTepercaya` harus memverifikasi sesi autentikasi aktif dan status pencabutan.
2. `izinkan` harus menerapkan izin per subjek, layanan, metode, dan keadaan perangkat. Jangan mempercayai nama peran dari renderer.
3. `eksekusi` hanya boleh memetakan kombinasi layanan/metode yang sudah di-allowlist ke layanan native.
4. `tulisAudit` harus persisten, tahan manipulasi, dan gagal-tertutup.
5. Eksekutor harus menghormati AbortSignal, menerapkan validasi domain, idempotensi untuk mutasi, readback, serta pemulihan bila hasil operasi timeout tidak diketahui.

## Batas yang belum diklaim
Dispatcher ini adalah orkestrator host, bukan daemon IPC yang sudah berjalan. Belum ada transport native antarproses, autentikasi OS/kernel, implementasi layanan perangkat, atau bukti hardware/ISO. Tidak ada ketergantungan Linux, DBus, WebKit, atau shell pada modul ini.

## Pengujian
`npm run test:native-system-ipc-dispatcher-v1`
