# Fase 446 — pemantauan sesi WebSocket berkala

## Perilaku
- Koneksi yang berhasil melewati handshake dengan `pemeriksaSesiAktif` diperiksa ulang secara berkala.
- Interval bawaan 30.000 ms; atur `intervalVerifikasiSesiAktifMs` untuk kebutuhan deployment. Nilai `0` menonaktifkan pemeriksaan berkala.
- Pemeriksaan berjalan serial. Sesi tidak aktif, hasil selain `true`, atau exception dari pemeriksa akan memutus koneksi dengan kode aplikasi `4001` (fail-closed).
- Timer dibatalkan ketika soket ditutup atau server dihentikan.
- Pemeriksa harus membaca sumber sesi otoritatif yang sama dengan validasi handshake; jangan memakai klaim dari klien sebagai status sesi.

## Uji
```sh
npm run test:realtime-session-monitor-v446
```

Tes memakai penjadwal palsu deterministik untuk memeriksa reschedule, pencabutan, exception, serialisasi pemeriksaan, pembatalan timer, dan interval nol. Integrasi server memakai timer Node.js standar.

## Batas
Pemantauan berkala membatasi jendela koneksi lama yang kehilangan event Pub/Sub saat subscriber offline hingga kira-kira satu interval pemeriksaan ditambah waktu respons penyimpanan sesi. Ini bukan pengganti pencabutan Pub/Sub; keduanya bekerja sebagai lapisan pertahanan.
