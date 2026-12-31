# Fase 718 — ABI adapter C untuk syscall x86_64

## Kontrak pemanggilan dari assembly

Adapter menyediakan satu argumen integer/pointer menurut System V AMD64:
- `RDI`: alamat `nus_x86_64_syscall_c_call_packet_t`.
- `RAX`: status adapter saat kembali.
- Packet membawa ABI CPU-local, process manager, scheduler, task aktif,
  operasi copy/platform, user RSP/RIP/RFLAGS, nomor syscall, dua argumen,
  dan pointer hasil.

Pemilihan satu pointer menghindari pemanggilan assembly dengan lebih dari enam
argumen integer/pointer dan membuat penempatan argumen internal ke bridge
menjadi tanggung jawab compiler C.

## Prasyarat assembly

Sebelum `CALL` ke adapter, entry assembly wajib:
1. sudah berpindah ke stack kernel yang valid;
2. menyimpan semua register user yang harus dipertahankan;
3. menyediakan packet pada memori kernel yang stabil dan aligned minimal 8 byte;
4. memastikan `RSP % 16 == 0` tepat sebelum `CALL` (sehingga callee masuk
   dengan `RSP % 16 == 8`);
5. memastikan GS CPU-local, task aktif, address space, serta kebijakan
   interrupt/preemption sudah benar.

Stack alignment ini adalah prasyarat caller, bukan sesuatu yang bisa
dibuktikan oleh pengujian host pada fungsi C biasa.

## Implementasi dan pengujian

Fungsi `nus_x86_64_syscall_c_adapter_dispatch` memvalidasi packet dan
meneruskan seluruh field ke GS dispatch bridge. Pengujian menjalankan jalur
packet -> adapter -> bridge -> process resolver -> dispatcher untuk
PROCESS_ID, syscall tak dikenal (-ENOSYS), frame user tidak valid, dan
argumen null.

## Batas klaim

Adapter ini sudah dapat diuji dan dipanggil dari C, tetapi belum dipanggil oleh
label machine-code `syscall_entry`. Belum ada perubahan pada MSR, GS_BASE,
stack provisioning, atau scheduler context switch. Pengujian host tidak
membuktikan alignment aktual pada hardware entry, register preservation,
interrupt nesting, atau SMP. Integrasi assembly harus menjadi fase tersendiri
setelah packet/kernel storage dan lifetime context dipastikan aman.
