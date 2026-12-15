# Phase 175 — API State Per-CPU ARM64

Status: implementasi API dasar dan uji host; belum mengaktifkan SMP.

## Implementasi

- Menambahkan `nusantara_arm64_percpu_t` dengan alignment minimum 16 byte.
- Menambahkan magic dan versi struktur untuk menolak pointer/state yang tidak valid.
- Menyimpan logical CPU ID, router exception, integrasi IRQ scheduler, layanan syscall, dan puncak stack exception.
- Menambahkan lifecycle bertahap: prepare → bind → ready.
- Menolak struktur salah alignment, stack salah alignment, objek subsistem null, perubahan binding setelah ready, dan pemasangan CPU yang belum ready.
- Menambahkan accessor CPU saat ini. Pada AArch64 accessor memakai `TPIDR_EL1`; pada host memakai slot simulasi untuk pengujian.
- Menambahkan pengujian dua struktur CPU yang berbeda, transisi lifecycle, validasi magic, alignment, dan accessor current.
- Menambahkan host test serta kompilasi silang AArch64 ke workflow ARM64.

## Aturan keselamatan

Objek per-CPU dan semua objek yang ditunjuk harus memiliki masa hidup stabil. Jangan mengubah field setelah CPU siap kecuali ada protokol sinkronisasi khusus. API ini belum menyediakan alokasi per-CPU, startup CPU sekunder, atomik status online, atau pengamanan scheduler SMP.

Pada target AArch64, `set_current()` menulis `TPIDR_EL1` dan menjalankan ISB. Pemanggil wajib memanggilnya hanya dari EL1 dengan IRQ tetap termask sampai vector, stack, router, dan layanan siap.

## Kriteria pengujian

- Host test mencetak `Phase 175 ARM64 per-CPU state API: PASS`.
- Kompilasi silang `percpu.c` untuk `aarch64-none-elf` dengan `-Wall -Wextra -Werror -pedantic` lulus.
- Tidak ada klaim boot multi-core atau dukungan SMP penuh pada fase ini.

## Berikutnya

Phase 176 akan menghubungkan state ini ke exception dispatch sehingga setiap CPU mendapatkan router dan konteks yang berasal dari `TPIDR_EL1`. Phase 177 baru menambahkan startup CPU sekunder dan publikasi status online.
