# Phase 202 — Persiapan sumber daya CPU sekunder

## Tujuan
Menyiapkan satu bundle sumber daya per kandidat CPU sekunder sebelum pemanggilan PSCI CPU_ON. Phase ini menyatukan struktur per-CPU dan descriptor boot yang sebelumnya harus disiapkan terpisah oleh pemanggil.

## Implementasi
- Menerima kandidat hasil planner dan bundle sumber daya caller-owned.
- Memvalidasi MPIDR unik, logical ID unik, pointer/alignment descriptor dan per-CPU, slot yang masih kosong, layanan per-CPU yang wajib tersedia, serta batas dan alignment stack.
- Menolak stack yang saling tumpang tindih, stack yang menimpa descriptor/per-CPU, dan storage antar-CPU yang bertumpang tindih.
- Melakukan seluruh preflight sebelum menulis satu pun slot.
- Menyiapkan data per-CPU, mengikat exception router/IRQ scheduler/syscall service, menandai per-CPU READY, lalu membentuk descriptor boot PREPARED.
- Menyediakan jumlah bundle yang berhasil disiapkan untuk mendiagnosis kegagalan tak terduga setelah preflight.

## Kontrak platform
Pemanggil tetap harus menyediakan memori yang benar-benar dialokasikan, dipetakan, dapat diakses semua PE yang relevan, serta memiliki umur yang cukup. Alamat stack yang diberikan merupakan rentang virtual/CPU-accessible pada konteks entry yang sesuai; helper ini tidak menerjemahkan alamat ke fisik, mengalokasikan stack, atau melakukan cache clean/barrier.

## Batasan
Phase 202 tidak mengirim PSCI CPU_ON, tidak menjalankan CPU sekunder, tidak menginisialisasi GIC, tidak mengaktifkan scheduler, dan tidak membuktikan SMP/QEMU. Status PREPARED hanya berarti struktur sumber daya lolos kontrak persiapan.

## Validasi
Workflow khusus mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan menjalankan pengujian host untuk batch dua CPU, descriptor/per-CPU siap, MPIDR duplikat, serta overlap stack. Ini adalah pengujian kontrak host, bukan uji perangkat keras.
