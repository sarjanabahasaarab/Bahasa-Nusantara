# Fase 503 — Audit Alokasi Blok Tanpa Pemilik

## Perubahan
Validasi filesystem saat boot kini melakukan pemeriksaan dua arah:
- Setiap blok yang dirujuk extent file harus berada dalam bitmap sebagai blok teralokasi (pemeriksaan yang sudah ada).
- Setiap blok teralokasi pada area data di luar wilayah reserved dan bitmap harus dimiliki tepat satu extent file.

Pemeriksaan extent yang sudah ada memastikan tidak ada overlap antar-extent. Fase ini menjumlahkan seluruh blok extent dan membandingkannya dengan jumlah bit alokasi pada area data. Ketidaksesuaian ditolak sebagai `NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR`.

Dengan begitu, blok yang tertinggal sebagai alokasi yatim setelah transaksi/kerusakan metadata tidak diam-diam diterima saat volume dipasang.

## Pengujian
Regresi menambahkan satu bit teralokasi pada blok data yang tidak dimiliki extent mana pun dan memastikan validasi menolak volume tersebut. Kasus valid dan kasus padding bitmap Fase 502 tetap diuji.

```sh
clang -std=c11 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined \
  -iquote src/runtime/os/arch/arm64 \
  pengujian/os/uji_arm64_file_manager_boot_recovery_fase310.c \
  src/runtime/os/arch/arm64/file-manager-boot-recovery-v1.c \
  src/runtime/os/arch/arm64/file-manager-superblock-v1.c \
  src/runtime/os/arch/arm64/file-manager-block-storage-v1.c \
  src/runtime/os/arch/arm64/file-manager-delete-journal-v1.c \
  src/runtime/os/arch/arm64/file-manager-journal-v1.c \
  -o /tmp/fm-boot-recovery
/tmp/fm-boot-recovery
```

## Batasan
Pemeriksaan menganggap seluruh blok teralokasi di luar reserved/bitmap dimiliki oleh extent file. Area metadata/jurnal khusus harus dicakup dalam wilayah reserved oleh format volume. Belum ada klaim pengujian pada perangkat penyimpanan fisik.
