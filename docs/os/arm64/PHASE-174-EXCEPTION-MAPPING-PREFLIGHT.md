# Phase 174 — ARM64 exception vector and stack mapping preflight

## Tujuan
Mencegah aktivasi MMU sebelum tabel exception, stack exception, dan kode transisi memiliki pemetaan identitas yang benar.

## Pemeriksaan
- VBAR_EL1 2 KiB aligned dan tabel vector tepat 2 KiB.
- Vector dan transition code berada dalam kernel-image role, terpetakan identity, AttrIdx 0, executable pada EL1 (PXN=0, UXN=1).
- Exception stack berada dalam STACK role, batas atas 16-byte aligned, identity mapped, AttrIdx 0, PXN+UXN.
- Role kernel-image dan stack wajib tercantum dalam manifest.

## Batasan
Preflight ini read-only. Tidak memasang VBAR_EL1/SP_EL1, tidak mengubah TTBR0_EL1, dan tidak mengaktifkan MMU. Pemanggil harus memastikan stack aktif dan alamat kode transisi sesuai dengan kode yang benar-benar dijalankan. Tes host bukan bukti boot QEMU atau perangkat keras.

## Validasi
Workflow khusus mengompilasi C dengan -Wall -Wextra -Werror -pedantic dan menjalankan uji kontrak.
