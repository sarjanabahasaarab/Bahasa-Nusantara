# Phase 137 — Reclamation Slot Task Setelah Reap

## Tujuan
Mengembalikan slot scheduler untuk digunakan ulang setelah task TERMINATED benar-benar selesai di-reap. ID task tidak pernah digunakan ulang.

## Perubahan
- API `nusantara_os_scheduler_release_terminated` hanya menerima task berstatus TERMINATED.
- Pelepasan slot mengosongkan seluruh metadata task dan mengubah slot kembali menjadi UNUSED.
- Penghitung task aktif tidak dikurangi lagi karena penghitung sudah dikurangi saat terminate.
- ID monotonik (`next_id`) tetap dipertahankan sehingga task baru mendapat ID berbeda.
- ARM64 process scheduler memanggil pelepasan slot setelah address space proses berhasil dihancurkan dan binding dibersihkan.

## Urutan lifecycle
1. Task keluar dan berubah menjadi TERMINATED.
2. Scheduler memilih task lain atau berpindah ke kernel idle context.
3. Reaper memastikan address space proses tidak sedang aktif.
4. Reaper menghancurkan process bootstrap/address space.
5. Binding dilepas dan slot scheduler dikembalikan menjadi UNUSED.
6. Slot dapat dipakai task baru dengan ID baru.

Slot TERMINATED tidak boleh dilepas sebelum resource eksternal selesai dihancurkan. Pemanggil kernel wajib melakukan operasi lifecycle ini dalam critical section yang sesuai agar tidak ada race dengan scheduler/IRQ.

## Pengujian
- Penolakan pelepasan task READY/RUNNING dan ID yang tidak dikenal.
- Reap task menurunkan jumlah task aktif tepat satu kali.
- Slot dapat digunakan ulang, metadata lama dibersihkan, dan ID baru tetap unik.
- Integrasi ARM64: proses B exit ke proses A, address space B di-reap saat A aktif, lalu slot B digunakan task baru.
- Kompilasi strict C11 dengan `-Wall -Wextra -Werror -pedantic`.

## Batasan
Kontrak host ini belum mengukur race SMP/TLB shootdown atau sertifikasi perangkat fisik. Reaper tetap bertanggung jawab memastikan tidak ada referensi eksternal yang masih menunjuk ke metadata task sebelum slot dilepas.
