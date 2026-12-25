# Phase 621 — NIR Live Interval Analysis and Spill Planning

Perencana ini mengubah fungsi NIR satu basic block menjadi rentang hidup SSA, menggunakan linear-scan allocator yang sudah ada, memetakan indeks register abstrak ke register x86-64, dan menetapkan offset spill deterministik dalam frame 16-byte aligned.

Batasan yang disengaja:
- Hanya fungsi satu basic block tanpa Phi/control flow.
- Hanya nilai i64 yang dimasukkan ke register plan.
- Modul menghasilkan rencana alokasi dan slot spill, belum mengeluarkan load/store spill atau mengubah NIR lowerer Phase 607.
- Pemakaian lintas blok, register pressure di sekitar call, callee-save policy dan live-range splitting lintas CFG memerlukan fase lanjutan.

Jalankan `npm run test:nusantara-nir-live-intervals-v621`.
