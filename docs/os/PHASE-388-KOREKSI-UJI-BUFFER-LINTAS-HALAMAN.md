# Fase 388 — Koreksi fixture validasi buffer lintas halaman

## Temuan
Pengujian 52.45 bermaksud memvalidasi buffer yang melewati tepat tiga halaman dan memastikan halaman tengah yang hanya memiliki izin WRITE ditolak saat operasi READ.

Alamat awal `0x0042_0FFE` dan panjang `0x2004` sebenarnya menjangkau empat halaman, bukan tiga:
- `0x0042_0000`
- `0x0042_1000`
- `0x0042_2000`
- `0x0042_3000`

Halaman terakhir tidak dipetakan. Validator dengan benar mengembalikan `UNMAPPED_MEMORY (-4)` saat memeriksa alamat akhir, sebelum mencapai pemeriksaan halaman tengah. Jadi hasil `-4` bukan kegagalan validasi izin baca.

## Perbaikan
- Ubah panjang 52.45 menjadi `0x1004`, sehingga rentang mencakup tepat tiga halaman dan halaman tengah yang tidak dapat dibaca terdeteksi sebagai `READ_PROTECTION_VIOLATION (-10)`.
- Tambahkan 52.49 untuk mengunci perilaku terpisah: rentang yang benar-benar berakhir pada halaman tidak dipetakan harus tetap menghasilkan `UNMAPPED_MEMORY (-4)`.

## Batas klaim
Perubahan ini memperbaiki fixture pengujian, bukan mengubah validator memori. Hasil akhir tetap menunggu CI GitHub Actions pada commit PR.
