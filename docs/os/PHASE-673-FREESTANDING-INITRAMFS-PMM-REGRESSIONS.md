# Phase 673 — Freestanding initramfs and PMM regression repair

## Temuan dari CI

Tiga kegagalan fungsional yang berbeda ditelusuri ke penyebab konkret:

1. Build native x86_64 Phase 528, yang juga menjadi prasyarat Phase 597, Phase 638, dan Phase 581, mengompilasi `09-initramfs-rofs.c` tanpa header string freestanding. Compiler kemudian mengambil host `/usr/include/string.h` dan gagal karena header glibc internal tidak tersedia untuk target `x86_64-unknown-none-elf`.
2. Uji transaksi PCI MMIO Phase 590 mengubah `r.last_byte` untuk menguji rentang tidak valid, tetapi tidak memulihkannya sebelum pengujian ownership-token berikutnya. Kegagalan terjadi di fixture pengujian, bukan pada implementasi transaksi MMIO.
3. Uji pool page-table ARM64 Phase 170 menyediakan bitmap 8 byte untuk 64 frame. PMM menyimpan dua bit per frame, sehingga ukuran minimum yang benar adalah 16 byte.
4. Fixture hardening ISO Phase 520 menyalin seed builder TypeScript yang memakai top-level `await`, tetapi tidak membawa metadata `package.json` bertipe ESM. Saat dijalankan di direktori sementara, `tsx` memilih format CommonJS dan menolak top-level `await`.

## Perbaikan

- Kompilasi `09-initramfs-rofs.c` memakai direktori header freestanding x86_64 yang sama dengan parser newc.
- Header string freestanding menambahkan deklarasi `memcpy`, yang memang dipakai oleh ROFS dan implementasinya sudah disediakan oleh `freestanding-memory.c`.
- Fixture Phase 590 mengembalikan `last_byte` ke rentang valid setelah kasus malformed-range.
- Fixture Phase 170 menghitung ukuran bitmap dari 64 frame × 2 bit/frame, dibulatkan ke byte.
- Fixture Phase 520 membuat `package.json` minimal dengan `type: module` agar seed builder tetap dikompilasi sebagai ESM di direktori sementara.

## Validasi yang ditargetkan

- Phase 526 freestanding native object build.
- Phase 528 native payload build dan QEMU PCI boot.
- Phase 597 bootstrap PMM runtime wiring.
- Phase 581 PC ISO build/checksum/boot validation.
- Phase 638 BIOS/UEFI installer loopback validation.
- Phase 590/592 PCI MMIO transaction regression.
- Phase 520 ISO release-hardening fixture (dipanggil sebagai bagian preflight Phase 581).
- Phase 170 ARM64 PMM-backed page-table pool regression.

## Batasan

Perbaikan ini memperbaiki build dan fixture yang gagal; bukan bukti ISO final telah siap instalasi. Keberhasilan baru dapat dinyatakan setelah workflow yang relevan selesai pada commit PR ini. Boot QEMU Phase 50 dengan 19 sentinel yang sudah berhasil pada main tetap merupakan bukti terpisah untuk jalur boot kernel yang lebih awal, bukan bukti keberhasilan native PCI payload atau installer.
