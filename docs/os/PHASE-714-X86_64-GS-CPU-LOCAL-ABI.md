# Fase 714 — ABI Prefix GS CPU-local x86_64

## Tujuan
Mendefinisikan prefix data yang kompatibel dengan instruksi bootstrap yang
sudah ada. Handler saat ini membaca stack syscall dari `GS:[0]` dan menyimpan
user RSP ke `GS:[8]`. Karena itu dua offset tersebut tidak boleh bergeser.

## Layout ABI

| Offset | Ukuran | Field | Konsumen |
|---:|---:|---|---|
| 0 | 8 byte | syscall_stack_top | `mov rsp, gs:[0]` |
| 8 | 8 byte | saved_user_rsp | `mov gs:[8], rsp` |
| 16 | 8 byte | extended_state pointer | Integrasi dispatcher berikutnya |
| 24 | 8 byte | cpu_id | Validasi CPU owner |
| 32 | 8 byte | abi_version | Validasi versi |

Static assertions mengunci offset 0, 8, dan 16. Init memeriksa stack kernel
canonical dan alignment 16 byte, serta konsistensi CPU ID/stack dengan state
Fase 713. Validasi memeriksa versi, pointer non-null/alignment, dan konsistensi
state. Validasi pemetaan memori pointer harus dilakukan oleh platform memory
manager; pemeriksaan angka pointer host tidak digunakan karena fixture host
tidak berjalan pada virtual-address layout kernel.

## Batas integrasi

- Struktur ini belum dipasang pada alamat `CPU_LOCAL_BASE` di encoder.
- Belum menulis `IA32_GS_BASE` atau `IA32_KERNEL_GS_BASE` saat AP bring-up.
- Belum mengganti GS data bootstrap statis atau menghubungkan C dispatcher.
- Caller harus memastikan objek ABI dan extended state berada di memori kernel
  yang dipetakan dan lifetime-nya mencakup seluruh pemakaian GS.
- Satu objek harus dimiliki satu logical CPU; jangan berbagi antara CPU.

## Pengujian

Jalankan `sh pengujian/os/uji_x86_64_gs_cpu_local_abi_fase714.sh`.
Tes C11 mengunci layout prefix, menguji dua CPU, dan memeriksa penolakan
versi/stack yang tidak valid. Pengujian host tidak membuktikan eksekusi WRMSR,
SWAPGS, AP startup, atau SMP.
