# Fase 485 — Factory dan Bridge Outbox WebSocket Lintas Platform

## Tujuan
Menyediakan satu antarmuka penyimpanan `PenyimpananPesanTertundaWebSocket` untuk Browser, Android, dan Desktop tanpa mengubah mesin outbox maupun transport.

## Implementasi
- `websocketClientOutboxNativeBridge.ts`: adaptor bridge native dengan operasi `outbox.simpan`, `outbox.daftar`, dan `outbox.hapus`.
- `websocketClientOutboxFactory.ts`: factory pemilihan penyimpanan eksplisit untuk `browser`, `android`, dan `desktop`.
- Browser memakai IndexedDB Fase 482; Android memakai host SQLite Fase 483; Desktop memakai host SQLite Fase 484.
- Platform tidak ditebak melalui user-agent. Host harus memilih platform dan menyediakan bridge native untuk Android/Desktop.
- Semua hasil daftar difilter kembali berdasarkan identitas akun.

## Kontrak bridge native
- `outbox.simpan({platform,pesan})` -> `{berhasil:true}`
- `outbox.daftar({platform,identitasPengguna})` -> array record
- `outbox.hapus({platform,identitasPengguna,idPesan})` -> `{dihapus:boolean}`

Host wajib memetakan operasi tersebut ke penyimpanan SQLite masing-masing, mengautentikasi konteks sesi, memvalidasi record, dan melakukan operasi database secara aman. Jangan menerima `platform` atau identitas akun dari konten pesan sebagai otoritas keamanan; identitas sesi harus diverifikasi oleh host.

## Batasan
Fase ini menyediakan kontrak dan adaptor TypeScript, bukan implementasi IPC/JNI/C ABI di host Android/Desktop. Factory tidak otomatis mengaktifkan native bridge. Integrasi lifecycle dan wiring host menjadi pekerjaan berikutnya. Tidak ada klaim exactly-once global; ID stabil dan ACK final tetap menjadi dasar deduplikasi.

## Pengujian
`npm run test:realtime-websocket-outbox-platform-v485`
