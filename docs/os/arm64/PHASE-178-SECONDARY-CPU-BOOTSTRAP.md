# Phase 178 — Bootstrap CPU sekunder ARM64

## Tujuan
Menyediakan handoff aman dari CPU utama ke CPU sekunder setelah permintaan PSCI CPU_ON. Phase ini menyiapkan stack privat dan konteks per-CPU sebelum CPU sekunder boleh dianggap online.

## Implementasi
- Descriptor handoff cache-line aligned berisi logical ID, MPIDR target, stack top, pointer per-CPU, dan state atomik.
- State lifecycle: EMPTY → PREPARED → ENTERED → ONLINE; kegagalan validasi atau setup menghasilkan FAILED.
- Publikasi state menggunakan operasi atomik acquire/release.
- Assembly entry mengambil context_id PSCI, memvalidasi pointer dasar dan alignment stack, mengatur SP, lalu memanggil bootstrap C.
- Bootstrap C memastikan descriptor cocok dengan logical ID, state per-CPU valid dan READY, mencegah pemanggilan ganda dengan compare-exchange, memasang TPIDR_EL1 melalui accessor per-CPU, lalu menerbitkan ONLINE.
- Offset stack_top (24 byte) dan pointer per-CPU (32 byte) dijaga dengan static assertions agar assembly tidak diam-diam menyimpang dari layout C.

## Urutan integrasi platform
1. CPU utama menyiapkan stack dan objek subsistem CPU sekunder.
2. CPU utama menyiapkan/bind/mark-ready objek per-CPU.
3. Siapkan descriptor handoff dan lakukan cache maintenance yang diwajibkan platform bila memori tidak koheren.
4. Panggil PSCI CPU_ON dengan entry `nusantara_arm64_secondary_entry` dan context_id berupa alamat descriptor.
5. CPU sekunder mengatur stack melalui assembly, menjalankan bootstrap C, memasang TPIDR_EL1, lalu menerbitkan ONLINE.
6. CPU utama membaca state dengan acquire semantics; hanya state ONLINE yang membuktikan bootstrap C selesai.

## Pengujian
Host test mensimulasikan bagian C dari secondary bootstrap, menguji publikasi PREPARED/ONLINE, pengikatan per-CPU, pencegahan bootstrap ganda, dan descriptor rusak. Workflow mengompilasi C secara host dan AArch64 serta meng-assemble entry trampoline.

## Batasan
Belum ada integrasi otomatis ke boot-main/PSCI CPU_ON, discovery topology/MPIDR, cache maintenance platform-spesifik, GIC redistributor/SGI/IPI, scheduler SMP, atau QEMU multi-core proof. Status ONLINE di sini hanya berarti bootstrap CPU-local berhasil; bukan berarti CPU sudah menerima interrupt atau menjalankan task scheduler.
