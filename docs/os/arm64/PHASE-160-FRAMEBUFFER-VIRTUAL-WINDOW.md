# Phase 160 — Jendela Alamat Virtual Framebuffer ARM64

## Tujuan
Menyediakan pengelola reservasi rentang VA kernel untuk framebuffer sebelum PTE dibuat. Jendela ditentukan pemilik address-space dan harus sudah dicadangkan pada peta VA kernel.

## Implementasi
- Rentang awal dan panjang wajib page-aligned, tidak overflow, dan berada di bawah batas VA 48-bit.
- Alokasi memakai first-fit deterministik dan membulatkan kebutuhan ke halaman 4 KiB.
- Lease berisi slot dan generation agar salinan lease lama tidak dapat melepas alokasi baru yang kebetulan memakai slot yang sama.
- Metadata disediakan pemanggil; tidak ada heap allocation.
- Operasi allocate/release wajib diserialisasi oleh pemanggil.

## Batasan keselamatan
Modul ini hanya mengelola kepemilikan rentang VA. Ia tidak membuat PTE, tidak mengaktifkan MMU, tidak meng-unmap halaman, dan tidak menghubungkan diri ke boot-main. Pemanggil hanya boleh melepas lease setelah memastikan seluruh pemetaan terkait sudah dihapus. Rentang jendela harus dipastikan tidak bertabrakan dengan kernel image, stack, page tables, heap, atau perangkat lain.

## Validasi
Workflow Phase 160 mengompilasi uji kontrak C11 dengan `-Wall -Wextra -Werror -pedantic`, menguji alokasi, pembulatan halaman, pemakaian ulang rentang, lease usang, kapasitas, dan batas 48-bit.
