# Audit Batas Implementasi ABI Kernel–Userland Phase 51

Tanggal audit: 2026-12-06  
Cabang acuan: `main` setelah PR #469  
Status: **KONTRAK ABI TERSEDIA — JALUR x86-64 NATIVE ADA DI BOOTSTRAP, KELENGKAPAN KERNEL PRODUKSI MASIH PERLU DIVERIFIKASI**

## Ringkasan

Phase 51 menyediakan kontrak ABI userland x86-64 di lapisan TypeScript. Selain itu, repositori sudah memiliki implementasi instruksi mesin x86-64 pada `src/compiler/targets/kernel/x86-bootstrap-encoder.ts`. Kode bootstrap tersebut mengaktifkan EFER.SCE, mengatur IA32_STAR/LSTAR/FMASK, menyediakan label entry syscall, memakai SWAPGS, memilih stack kernel CPU-local, menangani beberapa nomor syscall, dan kembali melalui SYSRETQ.

Dengan temuan ini, pernyataan audit sebelumnya bahwa jalur CPU x86-64 `SYSCALL` belum ditemukan adalah **tidak akurat**. Tidak adanya direktori `src/runtime/os/arch/x86_64` bukan bukti bahwa tidak ada kode native x86-64: implementasi saat ini berada di encoder bootstrap yang menghasilkan byte mesin.

Namun, keberadaan handler bootstrap tidak otomatis membuktikan ABI syscall produksi yang lengkap, aman untuk multi-thread/multi-CPU, atau terhubung dengan dispatcher TypeScript. Phase 51 tidak boleh dianggap selesai untuk seluruh kebutuhan OS hanya berdasarkan kontrak TypeScript maupun keberadaan label handler.

## Bukti implementasi native yang ditemukan

1. `src/compiler/targets/kernel/x86-bootstrap-encoder.ts` menghasilkan bootstrap x86-64 dan menyetel EFER.SCE (serta NXE bila tersedia).
2. Encoder menulis IA32_GS_BASE dan IA32_KERNEL_GS_BASE, menaruh alamat stack syscall pada area GS CPU-local, lalu mengonfigurasi IA32_STAR, IA32_LSTAR (menuju label `syscall_entry`), dan IA32_FMASK.
3. Label `syscall_entry` menjalankan `SWAPGS`, menyimpan user RSP ke GS, beralih ke stack kernel, memulihkan DS/ES kernel, lalu memilih handler untuk syscall dasar `SYS_PROCESS_ID`, `SYS_CONSOLE_WRITE`, dan `SYS_PROCESS_EXIT`.
4. Jalur `sys_write` pada bootstrap membatasi pointer dan panjang ke rentang halaman user yang dipetakan sebelum membaca byte dan mengirimkannya ke UART. Nomor syscall yang tidak dikenal menghasilkan `-ENOSYS`; pointer yang ditolak menghasilkan `-EFAULT`.
5. Jalur balik umum memulihkan RBX, R11, RCX, user RSP, melakukan SWAPGS, lalu menjalankan SYSRETQ.
6. `pengujian/os/uji_usermode_fase50.ts`, `scripts/run-phase50-qemu.sh`, dan workflow `.github/workflows/kernel-boot-qemu.yml` menyediakan suite kontrak, pembentukan artefak, dan jalur validasi QEMU. Status lulus harus tetap ditentukan dari run CI terbaru dan bukti serial/sentinel, bukan dari nama workflow.

## Batas implementasi yang masih perlu ditutup

| Area | Status audit |
|---|---|
| Manifest ABI x86-64 versi 1.0.0 | Tersedia sebagai kontrak TypeScript |
| Decoder frame register dan signed return | Helper TypeScript; bukan pembacaan register CPU |
| Dispatcher TypeScript host | Tersedia; asinkron dan bukan dispatcher kernel freestanding |
| Native EFER.SCE + STAR/LSTAR/FMASK | Ada di bootstrap encoder |
| Native SYSCALL entry + SWAPGS | Ada di bootstrap encoder |
| Stack syscall GS CPU-local | Ada pada bootstrap; perlu bukti aman untuk tiap CPU/thread dan saat pergantian konteks |
| Preservasi seluruh register/frame ABI | Belum terbukti lengkap; handler bootstrap yang diperiksa menyimpan subset register secara eksplisit |
| Validasi RIP/RSP/flags untuk seluruh jalur return | Belum terbukti lengkap; jalur umum berakhir dengan SYSRETQ |
| Fallback SYSRETQ ke IRETQ untuk kondisi tidak aman | Belum ditemukan pada jalur handler yang diperiksa |
| Copyin/copyout generik berdasarkan address space pemanggil | Belum dibuktikan; syscall write bootstrap memakai rentang alamat yang dibatasi |
| Integrasi ke dispatcher kernel produksi dan scheduler thread | Belum dibuktikan dari handler bootstrap |
| QEMU Ring 3 | Ada fixture dan workflow; verifikasi klaim keberhasilan berdasarkan run CI dan artefak terbaru |
| Jalur syscall EL0 AArch64 | Ada implementasi dan suite uji tersendiri |

Catatan: `x86-bootstrap-encoder.ts` adalah sumber generator byte mesin, bukan file assembly mandiri yang mudah diaudit oleh compiler/assembler standar. Perubahan di dalamnya perlu diuji lewat build artefak dan QEMU, bukan hanya typecheck.

## Gerbang penyelesaian berikutnya

Sebelum menyebut ABI x86-64 siap produksi, tutup dan buktikan hal-hal berikut:

- Dokumentasikan layout frame syscall dan kontrak register yang benar-benar disimpan/dipulihkan oleh handler bootstrap.
- Pastikan stack syscall terpisah dan valid per CPU/thread; tangani pergantian proses/thread tanpa memakai stack bersama yang dapat bertabrakan.
- Validasi user RIP, user RSP, canonicality, dan bit RFLAGS yang diizinkan sebelum kembali ke Ring 3.
- Tambahkan fallback IRETQ ketika target RIP/RSP/flags tidak aman untuk SYSRETQ.
- Perluas uji preservasi register, syscall tidak dikenal, pointer tidak valid, dan pemulihan konteks setelah preemption.
- Hubungkan layanan syscall ke implementasi kernel freestanding yang menjadi sumber kebenaran, bukan dispatcher Promise/Date TypeScript.
- Sediakan copyin/copyout yang memeriksa pemetaan dan permission address space pemanggil serta menangani fault dengan aman.
- Jalankan QEMU x86-64 dan simpan ELF, serial log, debug log, sentinel report, versi toolchain, serta checksum sebagai artefak yang dapat diperiksa.

## Urutan kerja yang disarankan

1. Pertahankan bootstrap syscall yang sudah ada; jangan membuat entry handler kedua yang menduplikasi jalur.
2. Buat pengujian terarah untuk register preservation dan batas return SYSRETQ.
3. Perbaiki stack CPU-local dan integrasikan dengan siklus scheduler/thread setelah kontraknya jelas.
4. Tambahkan fallback IRETQ dan pengujian alamat/flags tidak aman.
5. Pisahkan kontrak ABI freestanding/kernel dari helper TypeScript host secara eksplisit.
6. Setelah bukti QEMU stabil, tetapkan manifest ABI untuk SDK dan paket aplikasi .NAS.

## Catatan kualitas

Dokumen ini adalah audit batas implementasi, bukan sertifikasi kernel. Implementasi native bootstrap memang ada; yang belum boleh diklaim adalah kelengkapan dan keamanan seluruh ABI produksi. Status harus diperbarui berdasarkan kode, uji target, log, dan artefak aktual. Jangan mengganti uji yang gagal dengan simulasi yang lebih longgar atau menganggap kelulusan TypeScript sebagai bukti eksekusi CPU.
