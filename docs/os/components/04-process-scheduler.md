# Komponen 04 — Proses, thread, scheduler dan CPU

## Status awal
**IMPLEMENTASI BELUM DIAUDIT ULANG PER BERKAS.** Daftar area kode di bawah adalah titik awal penelusuran, bukan bukti bahwa seluruh fungsi telah selesai.

## Tanggung jawab
Identitas proses, lifecycle, context switch, scheduler, syscall, affinity dan isolasi ruang alamat.

## Area repository untuk diaudit
src/runtime/os/abi; ProcessManager; fase process capability dan usermode

Sebelum menulis kode baru, petakan fungsi, file, tes, dan dependensi yang sudah tersedia. Pertahankan implementasi yang benar; perbaiki atau satukan yang tumpang tindih setelah seluruh pemakai dan tes teridentifikasi.

## Dependensi komponen
Kernel, memori, interrupt, IPC.

## Kontrak integrasi
- Sediakan antarmuka yang eksplisit, terversi bila kontrak lintas modul berubah.
- Validasi semua input, ukuran, alamat, identitas, status, dan hak akses pada batas modul.
- Kegagalan harus mengembalikan status/error yang terdokumentasi; jangan diam-diam berpura-pura berhasil.
- Hindari ketergantungan siklik. Arah dependensi harus mengikuti urutan pada `docs/os/components/README.md`.
- Adapter host untuk pengembangan harus dipisahkan dari implementasi native NUSANTARA OS.

## Kriteria penerimaan
PID reuse aman; context switch menjaga konteks; proses terisolasi; syscall divalidasi; starvation dan race diuji.

## Rencana pengujian minimum
1. Uji unit untuk kondisi normal, batas nilai, input rusak, dan kegagalan resource.
2. Uji integrasi dengan komponen prasyarat menggunakan mock/fake hanya untuk kontrak yang memang dapat disimulasikan.
3. Uji regresi pada jalur yang sudah ada sebelum perubahan.
4. Uji QEMU untuk perilaku boot/perangkat virtual yang relevan.
5. Uji perangkat fisik untuk klaim dukungan hardware; catat model, revisi firmware, ID perangkat, log, dan keterbatasan.

## Bukti yang wajib dicatat
- Path kode dan commit/PR.
- Perintah tes dan hasil CI.
- Log/artifact yang relevan.
- Konfigurasi QEMU atau identitas perangkat fisik.
- Bug terbuka, risiko, dan batas dukungan.

## Implementasi primitive scheduler (C11)
`src/runtime/os/components/04-scheduler.[ch]` menyediakan tabel tugas statis maksimum 64 entri, validasi ID/prioritas, status runnable, pemilihan prioritas tertinggi, dan round-robin untuk tugas dengan prioritas sama. Ini masih primitive scheduler host-testable: belum melakukan context switch CPU, penyimpanan register, preemption timer, affinity, sinkronisasi SMP, atau isolasi proses.

Tes regresi `test_04` memeriksa scheduler kosong, prioritas tertinggi, fairness tugas berprioritas sama, skip tugas non-runnable, ID duplikat, dan kondisi tidak ada tugas runnable.

## Riwayat perubahan
- PR #1209: primitive scheduler awal.
- Perbaikan lanjutan: pemilihan cyclic round-robin agar tugas dengan prioritas sama mendapat giliran; ditambah uji regresi.