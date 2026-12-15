# Fase 478 — Deduplikasi pesan dan pemulihan outbox lintas worker

## Tujuan

Menambahkan ledger inbox idempoten berbasis Redis untuk menahan duplikasi akibat relay at-least-once, crash worker, dan pengambilan ulang pesan oleh worker pengganti.

## Kontrak

- Kunci per ruang memakai Redis Cluster hash tag; operasi Lua satu-kunci bersifat atomik.
- `klaim` hanya memberi satu worker token aktif. Worker lain menerima status `sedang_diproses`.
- Status `selesai` menjadi penanda deduplikasi hingga retensi berakhir.
- Klaim yang lease-nya kedaluwarsa dapat diambil worker baru.
- Penyelesaian dan pelepasan memeriksa token pemilik; worker usang tidak dapat mengubah klaim baru.
- Waktu lease dihitung dari `TIME` di Redis, bukan jam lokal worker.
- Retensi default 24 jam; atur sesuai horizon replay dan kebutuhan penyimpanan.

## Batas jaminan

Fitur ini menyediakan klaim dan ledger deduplikasi atomik, **bukan jaminan exactly-once untuk efek samping eksternal**. Jika worker melakukan pembayaran, mengirim email, atau menulis ke database lain setelah klaim tetapi sebelum `tandaiSelesai`, crash pada celah tersebut masih dapat menyebabkan efek samping diulang saat lease diambil alih. Sink tujuan harus menerima idempotency key yang sama, atau perubahan efek samping dan status inbox harus berada dalam transaksi atomik pada penyimpanan yang sama. Jangan menandai selesai sebelum efek samping benar-benar berhasil.

Token worker wajib unik untuk setiap percobaan (ID acak kriptografis atau token fencing koordinator). Retensi harus lebih panjang daripada kemungkinan pesan di-replay. Setelah retensi habis, ID lama dapat diproses kembali.

## Pengujian

`npm run test:realtime-inbox-idempotency-v478` menjalankan Redis lokal nyata dan memeriksa balapan dua klien, penyelesaian, duplikasi, takeover setelah lease habis, penolakan token usang, dan pelepasan klaim.

Workflow Redis Integration menjalankan pengujian ini setelah Fase 477.
