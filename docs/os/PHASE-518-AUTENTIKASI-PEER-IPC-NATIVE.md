# Fase 518 — Autentikasi Peer IPC Native v1

## Tujuan
Mencegah proses yang tidak tepercaya menyamar sebagai layanan sistem atau memakai sesi milik koneksi lain.

## Alur
1. Host meminta tantangan untuk ID koneksi yang dibuat host.
2. Modul membaca identitas peer dari kredensial transport/OS tepercaya.
3. Modul membuat nonce acak melalui penyedia CSPRNG host.
4. Peer membuktikan kepemilikan kunci/kredensial dengan proof kriptografis.
5. Verifier host memeriksa proof yang terikat pada peer, koneksi, tantangan, nonce, dan versi protokol.
6. Tantangan dikonsumsi sebelum verifikasi asinkron untuk mencegah replay paralel.
7. Sesi terikat ke koneksi dan fingerprint kredensial; sesi kedaluwarsa atau dicabut saat koneksi ditutup.

## Batas keamanan
- Tidak ada algoritme kriptografi buatan sendiri. Host wajib memasok CSPRNG, verifier standar, serta pembacaan kredensial OS.
- Jangan pernah mengambil identitas peer, principal, atau status admin dari payload renderer.
- `bacaSesiTepercaya(idKoneksi)` dapat dipasang ke dispatcher Fase 515 per koneksi.
- Host harus memanggil `putuskan` saat kanal ditutup dan memastikan ID koneksi tidak dapat ditebak/dipalsukan oleh renderer.
- Modul ini belum menyediakan OS credential provider, kunci, transport pipe/socket, sandbox, atau daemon.

## Pengujian
`npm run test:native-ipc-peer-authentication-v1`
