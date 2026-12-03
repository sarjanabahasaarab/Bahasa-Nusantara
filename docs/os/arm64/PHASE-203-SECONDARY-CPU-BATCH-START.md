# Phase 203 — Pengendali batch CPU sekunder ARM64

## Tujuan
Menghubungkan descriptor boot yang telah disiapkan dengan permintaan PSCI CPU_ON secara berurutan, lalu menunggu status ONLINE dengan batas polling.

## Implementasi
- Melakukan preflight seluruh request sebelum permintaan firmware pertama.
- Memvalidasi descriptor PREPARED, alamat fisik descriptor, entry point, callback publikasi, conduit, dan batas polling.
- Menolak MPIDR, descriptor, atau objek boot yang duplikat sebelum CPU apa pun dilepas.
- Memanggil helper PSCI CPU_ON yang sudah ada, dengan callback publikasi descriptor.
- Menunggu status ONLINE per CPU; membedakan penolakan firmware, timeout, dan kegagalan bootstrap.
- Melaporkan accepted_count, online_count, dan failed_index.

## Semantik kegagalan
PSCI CPU_ON sukses berarti firmware menerima permintaan, bukan bukti CPU sudah ONLINE. Karena itu accepted_count dapat lebih besar daripada online_count. Jika CPU berikutnya gagal, CPU sebelumnya yang sudah ONLINE tidak dihentikan secara otomatis. Pemanggil wajib mempertahankan descriptor dan stack CPU yang sudah diterima firmware.

## Batasan
Helper ini tidak mengalokasikan resource, melakukan cache maintenance sendiri, menginisialisasi GIC, mengaktifkan scheduler, atau mengklaim SMP sudah aktif. Cache publication/barrier tetap disediakan callback platform. Pengujian host menggunakan transport PSCI tiruan untuk menguji kontrak, bukan firmware sungguhan atau QEMU multi-core.

## Validasi
Workflow khusus mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan menguji batch sukses, preflight duplikat tanpa side effect, serta penolakan firmware dengan pelaporan prefix yang telah ONLINE.
