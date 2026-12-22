# Fase 527 — Pembatasan input adapter VFS

Adapter VFS yang terikat pada kapabilitas kini menerapkan batas input sendiri, tidak hanya mengandalkan syscall dispatcher.

- Jalur absolut dibatasi maksimal 4096 byte, tiap segmen maksimal 255 byte, dan karakter kontrol ditolak.
- Operasi baca dan tulis dibatasi maksimal 1 MiB per panggilan.
- Panjang baca harus bilangan bulat aman dan tidak negatif.
- Data tulis wajib berupa Uint8Array.
- Offset seek harus bilangan bulat aman; nilai whence yang tidak dikenal ditolak.
- Pengujian negatif, ukuran berlebih, dan input salah tipe ditambahkan pada pengujian descriptor.

Batas keamanan: ini adalah hardening adapter runtime TypeScript. Bukan bukti penegakan di syscall native Ring0 atau pada perangkat keras.
