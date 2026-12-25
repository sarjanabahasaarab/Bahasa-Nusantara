# Phase 623 — ELF64 User Load Preflight

Modul murni `rencanakanPemuatanELF64` memeriksa header ELF64 x86-64, ET_EXEC, rentang program header, batas file/memori, alignment, flag W^X, rentang userland, overlap antarsegmen, dan entry point yang wajib berada pada segmen executable.

Fungsi tidak mengalokasikan frame, memetakan alamat, menyalin data, atau mengubah AddressSpace. Caller harus menyelesaikan preflight untuk seluruh berkas sebelum memulai operasi yang mengubah memori. ET_DYN sengaja ditolak karena loader ini belum menerapkan relokasi dan ASLR.

Uji: `npm run test:elf64-load-preflight-v623`.
