# Layanan Inventaris Kapabilitas Keamanan Android — Fase 423

Status: **agregasi laporan read-only; keputusan kepercayaan dan anti-rollback tetap nonaktif**.

## Perubahan

`AndroidSecurityCapabilityService` menggabungkan:
- status fitur StrongBox yang diiklankan Android;
- hasil pembacaan abstraksi `RootGenerationCounter`;
- status pembacaan dan generasi yang teramati (hanya jika pembacaan berhasil).

Layanan ini hanya menyajikan inventaris. Ia tidak memanggil `compareAndAdvance`, tidak mengubah counter, dan tidak memberi keputusan untuk memasang NAS, mempercayai penerbit, atau merotasi kunci root.

## Aturan fail-closed

- Provider null atau tidak tersedia: status counter `UNAVAILABLE`, generasi tidak diekspos.
- Pembacaan gagal atau melempar exception: status kegagalan, generasi tidak diekspos.
- Pembacaan berhasil: generasi boleh ditampilkan sebagai observasi, bukan bukti anti-rollback.
- `antiRollbackReady` selalu `false`; StrongBox dan keberhasilan read saja tidak membuktikan penyimpanan monotonik tahan rollback.

## Pengujian

Uji JVM mencakup provider tidak tersedia, pembacaan berhasil, kegagalan I/O, dan exception provider. Seluruh jalur memastikan `antiRollbackReady=false`. Pengujian ini memverifikasi logika layanan, bukan perangkat fisik atau jaminan hardware.

## Batasan

Belum ada backend counter hardware Android, provisioning, attestation, ataupun integrasi ke keputusan keamanan NAS/rotasi root. Setiap fitur yang membutuhkan anti-rollback harus tetap menolak operasi atau masuk mode terbatas sampai seluruh rantai hardware diverifikasi secara independen.
