# Phase 203 — Integrasi FDT GICv3 dan secondary CPU boot plan

## Tujuan
Menyatukan hasil discovery CPU topology, PSCI conduit, dan region fisik GICv3 ke dalam satu boot plan yang tervalidasi.

## API
`nusantara_arm64_fdt_build_secondary_boot_plan()` menghasilkan:
- Alamat dan panjang GIC Distributor.
- Daftar region GIC Redistributor.
- Daftar kandidat CPU sekunder yang enabled dan menggunakan PSCI.
- Conduit PSCI HVC/SMC.

## Keamanan dan batasan
- Semua buffer disediakan caller; tidak ada alokasi dinamis.
- Buffer scratch menampung hasil antara. Array keluaran dan struktur plan baru ditulis setelah seluruh discovery sukses.
- Tidak memetakan atau mengakses MMIO.
- Tidak memanggil PSCI CPU_ON.
- Tidak melakukan cache maintenance, menyiapkan stack, atau menandai CPU online.
- Kandidat CPU bukan bukti CPU sudah berjalan.

## Validasi
Workflow khusus mengompilasi seluruh parser dan integrasi dengan C11 ketat (`-Wall -Wextra -Werror -pedantic`). Uji kontrak memeriksa penolakan FDT tidak valid dan tidak berubahnya output publik pada kegagalan. Keberhasilan boot SMP masih memerlukan tahap CPU startup dan validasi QEMU multi-core.
