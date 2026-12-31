# Fase 712 — Kontrak Frame Syscall x86_64 Bootstrap

## Tujuan
Fase ini mengunci perilaku entry/return syscall yang sudah dihasilkan oleh
`X86BootstrapEncoder`. Tidak dibuat entry handler kedua dan tidak diubah ABI
register yang dipakai oleh program user saat ini.

## Frame aktual

Saat `SYSCALL` terjadi, CPU menaruh user RIP ke RCX dan user RFLAGS ke R11.
Handler bootstrap kemudian:
1. Menjalankan `SWAPGS` dan `CLD`.
2. Menyimpan user RSP ke `GS:[8]`.
3. Mengambil stack kernel dari `GS:[0]`.
4. Menjaga nomor syscall RAX selama pemulihan DS/ES.
5. Menyimpan RCX, R11, RBX, dan RDX pada stack kernel.
6. Menjalankan dispatch, lalu memvalidasi RIP/RSP dan membersihkan bit RFLAGS
   yang tidak boleh dipulihkan sebelum `SYSRETQ`.
7. Memulihkan RDX, RBX, R11, RCX, user RSP, menjalankan `SWAPGS`, lalu
   `SYSRETQ`.

RDI dan RSI adalah argumen syscall dan caller-saved pada ABI ini; keduanya
bukan bagian dari frame preservasi callee-saved. RAX berisi nilai balik.

## Batasan yang dikonfirmasi

- Bootstrap menginisialisasi satu slot GS dan satu stack syscall tetap pada
  alamat fisik bootstrap `0x00250000`.
- Kode ini merupakan jalur demonstrasi/validasi bootstrap satu CPU. Satu slot
  GS tersebut **bukan** bukti provisioning stack syscall untuk AP/SMP.
- State PID dan resume continuation masih berupa state global bootstrap.
  Karena itu jalur ini belum aman untuk proses paralel atau preemption yang
  membutuhkan konteks syscall per-thread.
- Modul dispatcher C Fase 711 tetap terpisah dan belum dipanggil dari label
  `syscall_entry`. Fase 712 tidak mengklaim integrasi tersebut.
- Tes fase ini memeriksa urutan byte mesin yang dihasilkan; hanya QEMU dengan
  artefak dan log terbaru yang dapat membuktikan eksekusi CPU.

## Pengujian

`pengujian/os/uji_x86_64_syscall_frame_contract_fase712.ts` memeriksa:
- prolog SWAPGS/CLD;
- penyimpanan user RSP sebelum perpindahan stack;
- preservasi nomor syscall saat DS/ES dipulihkan;
- urutan save/restore register frame;
- validasi target SYSRETQ dan sanitasi RFLAGS;
- provisioning stack bootstrap tunggal;
- jalur process-exit yang kembali ke continuation kernel.

## Gerbang fase berikutnya

Sebelum dispatcher C dihubungkan ke hardware entry, implementasi perlu
memperkenalkan struktur CPU-local yang benar-benar per-CPU, state syscall dan
resume per-thread, serta aturan sinkronisasi dengan scheduler. Jangan mengubah
bootstrap satu-CPU menjadi klaim SMP hanya dengan menggandakan alamat stack.
