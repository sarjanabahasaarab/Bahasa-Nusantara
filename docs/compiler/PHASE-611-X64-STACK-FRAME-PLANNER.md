# Phase 611 — Perencana stack frame x86-64

Modul ini merencanakan ukuran frame yang disejajarkan minimal 16 byte (atau alignment pangkat dua lebih besar), menghitung area lokal dan slot spill 8-byte secara default, serta menghasilkan offset negatif relatif RBP.

Batasan: modul ini hanya perencana layout. Belum mengeluarkan instruksi prologue/epilogue, belum mengintegrasikan hasil allocator, belum menerapkan saved-register area, red zone, outgoing call arguments, atau stack probing. Klaim ABI alignment hanya berlaku untuk ukuran frame setelah pola prologue RBP yang sesuai; emitter wajib menjaga aturan entry/exit System V AMD64.

Tes mencakup frame kosong, lokal + spill, alignment 32-byte, offset, serta penolakan ukuran/alignment invalid.
