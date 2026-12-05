# Phase 141 — Managed User-Root Deactivation Guard

## Temuan
Sebelumnya, `nusantara_arm64_address_space_deactivate` menerima alamat root fisik apa pun yang valid dan langsung mengosongkan `manager->active`. Jika pemanggil memberikan root milik address space pengguna lain yang masih terdaftar, bookkeeping menyatakan tidak ada address space aktif sementara TTBR0 tetap menunjuk tabel halaman pengguna. Proses tersebut berisiko dihancurkan dan frame tabel halamannya dilepas saat masih dipakai.

## Perbaikan
Sebelum memanggil callback `install_root`, fungsi kini memeriksa seluruh address space terdaftar. Root milik address space pengguna yang masih aktif/terdaftar ditolak dengan `NUSANTARA_ARM64_AS_INVALID_ARGUMENT`. Nilai `manager->active` dan root hardware tidak berubah ketika penolakan terjadi. Root kernel yang tidak dikelola manager tetap dapat dipasang.

## Pengujian
Pengujian C11 ketat mencakup:
- Penolakan root address space yang sedang aktif.
- Penolakan root address space pengguna lain yang tidak aktif.
- Pembuktian root aktif dan callback hardware tidak berubah setelah kedua penolakan.
- Deaktivasi berhasil ke root kernel.
- Kedua address space dapat dihancurkan setelah root kernel dipasang dan seluruh frame dilepaskan.

## Batasan
Manager belum memiliki identitas root kernel yang dikonfigurasi permanen. Pemeriksaan ini mencegah root user yang terdaftar dipakai sebagai root tujuan; validasi root kernel terhadap konfigurasi boot dan sinkronisasi TLB lintas-CPU tetap pekerjaan terpisah.
