# Fase 504 — Integritas Metadata Direktori saat Boot

## Perubahan
Validasi boot kini menolak jalur metadata yang tidak kanonis:
- komponen `.` dan `..`;
- pemisah berulang atau garis miring di akhir;
- garis miring terbalik;
- karakter kontrol ASCII dan DEL;
- jalur extent yang tidak kanonis, walaupun teksnya belum cocok dengan entri metadata.

Pemeriksaan hubungan induk-anak yang sudah ada tetap memastikan setiap entri non-root memiliki induk berupa direktori, bukan berkas. Dengan validasi jalur yang lebih ketat, metadata tidak dapat menyamarkan lokasi melalui komponen traversal.

## Regresi
Ditambahkan kasus jalur `/../dokumen.txt`, `/dir/./dokumen.txt`, karakter kontrol pada nama berkas, serta jalur extent nonkanonis. Kasus struktur valid, parent hilang, bitmap, dan extent tetap dijalankan.

## Perintah uji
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
Ini memvalidasi nama/jalur dan relasi metadata sebelum volume dinyatakan mounted. Belum mengimplementasikan scrub/repair otomatis; metadata yang tidak konsisten ditolak agar tidak diekspos.
