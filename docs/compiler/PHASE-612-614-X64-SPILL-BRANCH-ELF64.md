# Phase 612–614 — Spill emitter, percabangan rel32, dan ELF64 ET_REL

## Phase 612: Stack spill emitter
- Encoder x86-64 untuk MOV register ke [RBP+disp32] dan kebalikannya.
- Emitter spill/reload menerima slot yang sudah direncanakan dan memvalidasi slot/ukuran.
- Belum mengintegrasikan liveness allocator secara otomatis; pemanggil bertanggung jawab menentukan titik simpan dan pulih serta menjaga stack frame/prologue.

## Phase 613: Percabangan lokal
- Perakit satu bagian kode mendukung label unik, JMP rel32 dan Jcc rel32.
- Semua relokasi diselesaikan saat hasil diminta; label hilang, duplikat dan displacement di luar signed 32-bit ditolak.
- Belum mendukung simbol eksternal, PLT/GOT, relocations ELF atau cabang lintas bagian.

## Phase 614: ELF64 relocatable object
- Menghasilkan ELF64 little-endian ET_REL EM_X86_64.
- Bagian: .text, .shstrtab, .symtab dan .strtab.
- Menulis satu simbol global STT_FUNC yang menunjuk ke .text.
- Ini bukan ET_EXEC/ET_DYN dan belum berisi .rela.text; linker belum dapat menghubungkan simbol eksternal dari objek ini.

## Validasi
Tes byte-per-byte untuk store/load spill, patch rel32 JMP/Jcc, error label, dan struktur header/section ELF. Jalankan `npm run test:nusantara-x64-native-output-v612`.
