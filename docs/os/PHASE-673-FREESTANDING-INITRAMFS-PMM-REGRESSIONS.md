# Phase 673 — Freestanding initramfs and PMM regression repair

## Temuan dari CI

Tiga kegagalan fungsional yang berbeda ditelusuri ke penyebab konkret:

1. Build native x86_64 Phase 528, yang juga menjadi prasyarat Phase 597, Phase 638, dan Phase 581, mengompilasi `09-initramfs-rofs.c` tanpa header string freestanding. Compiler kemudian mengambil host `/usr/include/string.h` dan gagal karena header glibc internal tidak tersedia untuk target `x86_64-unknown-none-elf`.
2. Uji transaksi PCI MMIO Phase 590 mengubah `r.last_byte` untuk menguji rentang tidak valid, tetapi tidak memulihkannya sebelum pengujian ownership-token berikutnya. Kegagalan terjadi di fixture pengujian, bukan pada implementasi transaksi MMIO.
3. Uji pool page-table ARM64 Phase 170 menyediakan bitmap 8 byte untuk 64 frame. PMM menyimpan dua bit per frame, sehingga ukuran minimum yang benar adalah 16 byte.
4. Fixture hardening ISO Phase 520 menyalin seed builder TypeScript yang memakai top-level `await`, tetapi tidak membawa metadata `package.json` bertipe ESM. Saat dijalankan di direktori sementara, `tsx` memilih format CommonJS dan menolak top-level `await`.
5. Preflight reservasi Phase 651 memeriksa agregat free-frame counter sebelum memeriksa bitmap tiap frame. Jika satu frame dalam rentang memang tidak bebas dan counter konsisten dengan bitmap, hasil yang tepat adalah `NOT_FREE`, bukan `COUNTER_INVALID`.
6. Probe runtime PMM Phase 621 mengasumsikan setiap pemanggilan allocator selalu mengurangi free counter tepat satu. Allocator bootstrap juga dapat memperbaiki bit untuk fixed reservation yang masih keliru ditandai bebas saat scan pertama; perubahan counter harus dicocokkan dengan bitmap dan ownership, bukan dibandingkan mentah terhadap nilai sebelum scan.
7. Installer BIOS/UEFI Phase 638 hanya menyalin kernel. Setelah boot native mewajibkan modul initramfs bernama `nusantara-system-seed`, instalasi disk berhenti di validasi modul karena GRUB tidak mendaftarkan seed archive.

## Perbaikan

- Kompilasi `09-initramfs-rofs.c` memakai direktori header freestanding x86_64 yang sama dengan parser newc.
- Header string freestanding menambahkan deklarasi `memcpy`, yang memang dipakai oleh ROFS dan implementasinya sudah disediakan oleh `freestanding-memory.c`.
- Fixture Phase 590 mengembalikan `last_byte` ke rentang valid setelah kasus malformed-range.
- Fixture Phase 170 menghitung ukuran bitmap dari 64 frame × 2 bit/frame, dibulatkan ke byte.
- Fixture Phase 520 membuat `package.json` minimal dengan `type: module` agar seed builder tetap dikompilasi sebagai ESM di direktori sementara.
- Preflight Phase 651 memeriksa status setiap frame sebelum mengklasifikasikan ketidakcocokan agregat counter, dan menambah kasus uji khusus `COUNTER_INVALID`.
- Probe Phase 621 membandingkan free counter dengan jumlah bit bebas sebelum/sesudah alokasi, serta memastikan jumlah ownership bertambah tepat satu dan kembali pulih setelah release.
- Installer Phase 638 menerima arsip seed `newc-070701`, menyalinnya ke ESP, dan menambahkan perintah GRUB `module2` dengan nama modul yang sama dengan yang dicari kernel.

## Validasi yang ditargetkan

- Phase 526 freestanding native object build.
- Phase 528 native payload build dan QEMU PCI boot.
- Phase 597 bootstrap PMM runtime wiring.
- Phase 581 PC ISO build/checksum/boot validation.
- Phase 638 BIOS/UEFI installer loopback validation.
- Phase 590/592 PCI MMIO transaction regression.
- Phase 520 ISO release-hardening fixture (dipanggil sebagai bagian preflight Phase 581).
- Phase 621 native PMM live-bitmap runtime dan Phase 623 counter conservation.
- Phase 651 native initramfs reservation preflight.
- Phase 638 BIOS/UEFI loopback installation and QEMU boot with the initramfs module.
- Phase 170 ARM64 PMM-backed page-table pool regression.

## Batasan

Perbaikan ini memperbaiki build dan fixture yang gagal; bukan bukti ISO final telah siap instalasi. Keberhasilan baru dapat dinyatakan setelah workflow yang relevan selesai pada commit PR ini. Boot QEMU Phase 50 dengan 19 sentinel yang sudah berhasil pada main tetap merupakan bukti terpisah untuk jalur boot kernel yang lebih awal, bukan bukti keberhasilan native PCI payload atau installer.
