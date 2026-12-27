# Phase 672 — Status-bearing PMM frame-count snapshot

## Masalah

Scalar getter `nusantara_os_pmm_total_frames()` dan
`nusantara_os_pmm_free_frames()` mengembalikan `0` ketika guard gagal
diperoleh. Nilai tersebut tidak dapat dibedakan dari allocator yang benar-benar
memiliki nol frame. Pemanggil diagnostik atau kebijakan memori dapat salah
menafsirkan kegagalan sinkronisasi sebagai keadaan allocator yang valid.

## Perubahan

- Tambahkan `nusantara_os_pmm_frame_counts_t` untuk mengambil total dan free
  frame sebagai satu snapshot.
- Tambahkan `nusantara_os_pmm_get_frame_counts()` dengan nilai status eksplisit.
- Ambil kedua nilai di bawah satu guard yang sama agar keduanya berasal dari
  satu keadaan allocator yang konsisten.
- Jika argumen tidak valid atau guard gagal, keluaran tidak disentuh.
- Pertahankan getter scalar lama untuk kompatibilitas; dokumentasikan bahwa
  getter tersebut tetap mengembalikan nol pada kegagalan guard dan API snapshot
  harus diprioritaskan untuk kode baru.

## Validasi

Tes Phase 665 yang diperluas:
- memeriksa snapshot sukses setelah delapan thread menyelesaikan alokasi/bebas;
- memaksa callback acquire gagal;
- memastikan status `NUSANTARA_OS_PMM_GUARD_FAILURE` dikembalikan;
- memastikan kedua sentinel output tetap tidak berubah setelah kegagalan;
- mempertahankan uji konkurensi dan konservasi jumlah frame yang sudah ada.

Workflow juga mengompilasi allocator sebagai C11 freestanding untuk AArch64.

## Batasan

Ini memperbaiki kontrak observabilitas API allocator C portabel. Ini tidak
menghubungkan adapter PMM C tersebut ke allocator bootstrap assembly x86_64,
tidak mengaktifkan AP, dan bukan klaim bahwa SMP PMM PC sudah aktif.
