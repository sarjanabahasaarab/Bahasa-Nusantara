# Phase 161 — Integrasi Jendela Virtual dan Pemetaan Framebuffer ARM64

## Tujuan
Menghubungkan allocator jendela VA Phase 160 dengan mapper framebuffer Phase 158/159 tanpa melepaskan alamat virtual yang masih mungkin memiliki PTE.

## Perilaku
- Validasi descriptor menghasilkan rentang fisik page-rounded melalui validator FDT.
- Allocator memesan panjang rentang halaman tersebut, bukan sekadar byte_length framebuffer.
- Mapper memilih atribut RAM Normal Non-cacheable atau Device-nGnRE sesuai memory kind.
- Jika mapping berhasil, lease tetap aktif selama pemetaan hidup.
- Jika gagal sebelum PTE terpasang, lease dilepas otomatis.
- Jika mapper melaporkan PTE parsial, lease dipertahankan dan hasil menandai perlunya rebuild/clear page tables.

## Batasan keselamatan
Modul ini belum melakukan unmap dan tidak menyediakan pelepasan lease untuk mapping sukses. Pemilik address-space wajib menghapus seluruh PTE, melakukan invalidasi TLB yang diperlukan, baru kemudian memanggil release pada lease melalui API window Phase 160. Untuk hasil PARTIAL, jangan melepas lease sampai page tables yang mungkin berisi PTE parsial telah dibangun ulang atau dibersihkan. Operasi allocator tetap wajib diserialisasi oleh pemanggil.

Modul ini belum dipanggil dari boot-main, belum mengaktifkan MMU/MAIR, dan belum membuktikan output piksel pada perangkat fisik.

## Validasi
Workflow Phase 161 mengompilasi uji kontrak C11 dengan peringatan sebagai error. Kasus uji meliputi rentang 3 halaman akibat offset fisik, pelepasan lease ketika tidak ada PTE terpasang, serta retensi lease pada mapping parsial.
