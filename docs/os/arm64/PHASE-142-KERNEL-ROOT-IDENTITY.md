# Phase 142 — Designated Kernel Translation Root

## Temuan regresi Phase 141
Kernel address space QEMU juga terdaftar di address-space manager. Phase 141 menolak semua root terdaftar sebagai tujuan deactivation, sehingga secara tidak sengaja menolak root kernel yang sah. Ini memutus proses ketika harus meninggalkan EL0 dan beralih ke idle/kernel context. Pengujian lifecycle juga memakai rentang alamat sintetis yang akhirnya bertabrakan dengan root kernel 0x9000.

## Perbaikan
- Manager menyimpan `kernel_root_physical` yang ditetapkan eksplisit.
- Process scheduler mendaftarkan root kernel melalui `nusantara_arm64_address_space_set_kernel_root`.
- Jika root kernel sudah ditetapkan, deactivation hanya menerima root yang persis sama.
- Jika belum ditetapkan, deactivation tetap menolak root yang dimiliki address space terdaftar.
- Pengujian lifecycle memakai rentang root sintetis yang tidak tumpang tindih dengan root kernel.

## Validasi
Kontrak Phase 120 menguji root kernel terdaftar, penolakan root user lain, dan deactivation ke root kernel. Regresi Phase 123/124 dan lifecycle Phase 138 dijalankan kembali pada PR ini.

## Batasan
Root kernel masih ditetapkan oleh pemanggil process scheduler; belum diverifikasi terhadap sumber boot/firmware yang tepercaya. SMP/TLB shootdown lintas CPU tetap di luar cakupan.
