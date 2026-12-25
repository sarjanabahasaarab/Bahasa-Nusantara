# Phase 615–620 — Relokasi ELF, linker, executable, dan pipeline native

## Phase 615 — ELF64 RELA
Writer ET_REL menulis .text, .rela.text, .shstrtab, .symtab, dan .strtab. Mendukung entri R_X86_64_64, R_X86_64_PC32, dan R_X86_64_PLT32 serta simbol fungsi lokal/eksternal.

## Phase 616 — Linker internal
Linker statis menggabungkan unit kode, menempatkan simbol, menyelesaikan relokasi absolut 64-bit dan PC-relative 32-bit, serta menolak simbol hilang, definisi ganda, dan overflow.

## Phase 617 — Integrasi lowering
Pipeline native menghubungkan subset NIR i64 Phase 607 ke byte x86-64, objek ELF, resolusi/link statis, dan executable. Batas penting: allocator linear scan dan spill emitter belum diintegrasikan ke dalam lowerer; lowerer saat ini masih memakai strategi register terbatas dan menolak tekanan register berlebih. Pipeline hanya menerima subset yang didukung lowerer.

## Phase 618 — ELF executable
Builder membuat ELF64 ET_EXEC minimal dengan satu segmen PT_LOAD RX dan entry point tervalidasi. Ini adalah format executable user-mode sederhana; belum menambahkan PT_INTERP, stack, dynamic linking, relokasi runtime, atau integrasi syscall loader OS.

## Phase 619 — Validasi QEMU
CI QEMU harus memuat dan menjalankan hasil build untuk membuktikan eksekusi. Pembuatan header ELF saja bukan bukti program berjalan.

## Phase 620 — Runtime OS
Tahap berikutnya adalah integrasi loader ELF user-mode, mapping halaman, stack awal, ABI syscall, dan proses exit. Pipeline compiler belum mengubah runtime OS atau mengklaim aplikasi hasil kompilasi berjalan di perangkat fisik.
