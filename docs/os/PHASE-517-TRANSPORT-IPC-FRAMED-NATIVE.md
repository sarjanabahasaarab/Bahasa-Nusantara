# Fase 517 — Transport IPC Native Berbasis Frame

## Yang ditambahkan
- Framing 4-byte unsigned big-endian + payload JSON UTF-8.
- Decoder stream menangani header/payload yang terpecah lintas chunk dan beberapa frame dalam satu chunk.
- Batas ukuran frame tidak dapat melebihi batas protokol 64 KiB.
- Penolakan frame kosong, frame terpotong, UTF-8 tidak valid, JSON tidak valid, dan payload terlalu besar.
- Handler koneksi berurutan agar backpressure alami dan urutan respons tetap terjaga.
- Dispatcher Fase 515 menerima setiap pesan setelah decoder; respons dikirim dalam frame yang sama formatnya.

## Batas kepercayaan
Host harus membuat dispatcher terpisah untuk setiap peer setelah autentikasi peer native berhasil. Kanal bertanggung jawab memverifikasi kredensial peer dan mencegah renderer membuka kanal tepercaya. Modul ini tidak membuka socket/pipe OS sendiri dan tidak menyediakan autentikasi peer, daemon, sandbox, atau backend layanan. Tidak ada ketergantungan Linux, DBus, shell, atau Node pada format/framing.

## Pengujian
`npm run test:native-ipc-framed-transport-v1`
