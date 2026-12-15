# Fase 502 — Integritas Padding Bitmap saat Boot

## Perubahan
Pemeriksaan boot filesystem ARM64 kini memastikan bit padding pada byte terakhir bitmap bernilai nol apabila jumlah blok volume bukan kelipatan delapan.

Bitmap menyimpan satu bit per blok. Jika kapasitas volume berakhir di tengah byte, bit sisanya bukan blok yang sah dan tidak boleh menyatakan alokasi. Nilai nonzero pada bit tersebut kini membuat validasi gagal dengan status `NUSANTARA_ARM64_FM_BOOT_BITMAP_ERROR`; volume tetap tidak boleh diekspos sebagai mounted.

## Pengujian
Kasus regresi memakai volume 130 blok:
- bitmap dengan blok valid dan padding nol diterima;
- bit pertama di luar kapasitas volume ditolak.

Perintah CI:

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
Ini memperketat validasi metadata bitmap pada jalur boot yang sudah ada. Ini tidak menambahkan driver penyimpanan fisik atau mengklaim pengujian eMMC/NVMe/SD pada perangkat nyata.
