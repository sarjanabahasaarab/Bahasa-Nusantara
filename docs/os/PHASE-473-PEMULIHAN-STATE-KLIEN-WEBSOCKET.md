# Fase 473 — Pemulihan State Klien WebSocket setelah Failover

## Tujuan
Menyimpan cursor per ruang yang benar-benar diakui aplikasi dan memulihkannya pada node tujuan sebelum handoff dianggap selesai.

## API
- `ikuti(ruang, cursorAwal)`: mulai melacak ruang dan cursor.
- `akui(ruang, urutan)`: memajukan cursor tepat satu urutan setelah aplikasi menerapkan pesan.
- `tinggalkan(ruang)`: berhenti melacak ruang.
- `ambilKonteks()`: menghasilkan konteks kompatibel dengan `PengelolaHandoffReconnectWebSocket`.
- `pulihkan({idNodeTujuan, pulihkanRuang})`: memulihkan semua ruang secara paralel dan melakukan commit cursor secara atomik di sisi klien setelah seluruh ruang berhasil.

## Integrasi handoff
Gunakan `ambilKonteks: () => pelacak.ambilKonteks()` dan `pulihkanKonteks: async (_koneksi, konteks) => pelacak.pulihkan({ idNodeTujuan, pulihkanRuang })`. Implementasi `pulihkanRuang` harus memanggil endpoint sinkronisasi terautentikasi di koneksi baru dan mengembalikan cursor setelah snapshot/replay diterapkan serta diakui aplikasi.

## Keamanan dan batasan
Cursor hanya boleh dimajukan setelah aplikasi benar-benar menerapkan pesan. Kegagalan satu ruang membatalkan commit cursor seluruh ruang; efek tampilan yang sudah terlanjur diterapkan perlu idempotensi dari aplikasi. Modul ini tidak menyimpan tiket autentikasi dan tidak menurunkan otorisasi server. Batas ruang default 100.

## Pengujian
`npm run test:realtime-client-recovery-v473`.
