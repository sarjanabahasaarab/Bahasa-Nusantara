# Phase 832 — CPU-local finish/retire failure atomicity

## Tujuan
Memastikan transisi state machine syscall CPU-local yang ditolak tidak mengubah struktur state.

## Cakupan
- `finish` pada fase IDLE harus mengembalikan INVALID_STATE dan mempertahankan seluruh byte state.
- `retire` pada fase IDLE dan IN_SYSCALL harus mengembalikan INVALID_STATE tanpa mutasi.
- `finish` dan `retire` pada objek dengan magic tidak valid harus mengembalikan INVALID_ARGUMENT tanpa mutasi.
- Pemeriksaan menggunakan snapshot struktur dan `memcmp`.

## Validasi
Jalankan `pengujian/os/uji_x86_64_syscall_cpu_local_fase713.sh` dengan compiler C11 dan strict warnings. Hasil CI dan eksekusi lokal harus diperiksa secara terpisah; pembuatan PR bukan bukti tes lulus.

## Batasan
Perubahan hanya memperluas pengujian dan dokumentasi. Tidak mengubah implementasi produksi, assembly syscall, konfigurasi MSR, CR3, atau transisi Ring 3.
