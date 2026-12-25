# Phase 582 — Journal recovery dengan allowlist LBA

## Perubahan

- Menambahkan API `nus_fs_journal_batch_recover_durable_scoped`.
- Setiap target pada header journal harus sepenuhnya berada di salah satu rentang LBA yang diizinkan caller.
- Rentang allowlist harus nonzero, berada di dalam perangkat, tidak overlap satu sama lain, dan tidak overlap journal.
- API recovery lama tetap tersedia untuk kompatibilitas. Jalur mount baru wajib memakai varian scoped.
- Tes mensimulasikan crash setelah header COMMITTED, memastikan target di luar allowlist ditolak sebelum replay, lalu membuktikan replay berhasil saat seluruh target diizinkan.

## Alasan keamanan

Header journal adalah data di disk. CRC mendeteksi kerusakan tidak disengaja, tetapi tidak membuktikan target LBA memang bagian dari filesystem. Tanpa allowlist, header yang valid secara checksum dapat meminta recovery menulis ke blok lain di perangkat. Mount harus membatasi replay ke rentang metadata/data filesystem yang berasal dari superblock tervalidasi.

## Batas cakupan

API ini tidak menetapkan rentang allowlist sendiri. Pemanggil wajib membangun allowlist dari layout yang sudah divalidasi dan melarang superblock serta journal menjadi target. API tidak melakukan format disk.
