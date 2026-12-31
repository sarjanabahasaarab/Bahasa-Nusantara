# Fase 717 — Kontrak frame entry syscall x86_64

Fase ini mengunci layout frame yang dibentuk oleh prolog `syscall_entry`.
Urutan instruksi `push RCX`, `push R11`, `push RBX`, `push RDX`
menghasilkan layout pada alamat RSP saat ini:

| Offset | Isi |
|---:|---|
| +0 | RDX tersimpan |
| +8 | RBX tersimpan |
| +16 | R11 / user RFLAGS |
| +24 | RCX / user RIP |

Ukuran frame adalah 32 byte. RAX (nomor syscall), RDI, dan RSI tidak termasuk
dalam frame ini. Kode pemanggil harus menyimpan atau meneruskan ketiganya
secara terpisah sesuai calling convention yang dipilih.

## Implementasi

- Header C menyediakan struktur dengan static assertions untuk ukuran dan offset.
- Fungsi capture memvalidasi user RIP dan user RSP berada di lower canonical
  user range sebelum menyalin frame ke snapshot kernel.
- Pengujian host memeriksa layout, salinan field, batas bawah/atas user state,
  dan argumen null.

## Batas klaim

Fase ini belum mengubah encoder bootstrap, belum memanggil C bridge dari
`syscall_entry`, dan belum melakukan WRMSR/SWAPGS tambahan. Ini bukan bukti
transisi privilege, SMP, atau keamanan interrupt nesting. Integrasi berikutnya
harus menyepakati ABI pemanggilan C lengkap (termasuk RAX/RDI/RSI), alignment
stack, register caller/callee-saved, dan lifetime task/address-space sebelum
dispatcher dihubungkan ke hardware entry.
