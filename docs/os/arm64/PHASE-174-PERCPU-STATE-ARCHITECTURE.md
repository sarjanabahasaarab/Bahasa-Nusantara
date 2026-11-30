# Phase 174 — Arsitektur State Per-CPU ARM64

Status: rancangan teknis; belum merupakan implementasi SMP.

## Tujuan

Menetapkan kontrak state CPU-lokal sebelum mengubah jalur exception global menjadi jalur per-CPU. Phase ini sengaja memisahkan keputusan arsitektur dari perubahan assembly/vector agar startup CPU sekunder tidak membaca pointer yang belum siap.

## Temuan pada kode saat ini

- `exception.c` masih menyimpan `active_handler` dan `active_context` sebagai variabel global.
- Router Phase 172 menyimpan callback IRQ dan syscall dalam objek router, tetapi pemasangan router saat ini tetap melalui dispatcher global.
- Phase 173 menyediakan `nusantara_arm64_user_syscall_service_t` yang dapat dimiliki pemanggil dan dipisahkan dari adaptor global lama.
- IRQ scheduler masih menerima objek integrasi dan runtime melalui konteks eksplisit; belum ada pemetaan CPU lokal.
- Pencarian sumber ARM64 saat Phase 174 tidak menemukan pemakaian `TPIDR_EL1`. Ini perlu diverifikasi ulang pada setiap perubahan vector/assembly.

## Keputusan rancangan

### 1. Register penunjuk CPU lokal

Gunakan `TPIDR_EL1` sebagai register penunjuk `nusantara_arm64_percpu_t` pada EL1. Setiap CPU harus memasang pointer miliknya sendiri sebelum membuka mask IRQ atau mengaktifkan jalur exception yang memerlukan state per-CPU.

Register ini adalah mekanisme penunjuk, bukan tempat menyimpan seluruh state. Data tetap berada dalam struktur RAM yang dialokasikan dan disejajarkan.

### 2. Struktur konseptual

Struktur awal yang akan diimplementasikan pada Phase 175:

- magic dan versi struktur untuk validasi pointer;
- indeks CPU logis dan status online;
- pointer router exception milik CPU;
- pointer integrasi IRQ scheduler milik CPU;
- pointer layanan syscall yang dipilih untuk konteks eksekusi CPU;
- pointer stack exception/kernel yang digunakan oleh entry/exit;
- status inisialisasi bertahap agar handler dapat menolak state yang belum lengkap.

Field harus bertipe tetap, disejajarkan minimal 16 byte, dan tidak boleh bergantung pada alamat objek stack sementara.

### 3. Kepemilikan dan masa hidup

- Struktur per-CPU dialokasikan pada memori kernel yang stabil dan tidak boleh dipindah setelah pointer dipasang ke `TPIDR_EL1`.
- Router, scheduler integration, dan layanan syscall yang dirujuk harus hidup setidaknya selama CPU dapat menerima exception.
- CPU sekunder tidak boleh menandai dirinya online sebelum struktur, stack exception, router, dan layanan wajib siap.
- State per-CPU tidak boleh diinisialisasi ulang ketika CPU sedang menjalankan handler.

### 4. Publikasi dan urutan startup

Urutan minimum CPU boot:

1. Alokasikan dan nolkan struktur CPU.
2. Isi magic, versi, dan indeks CPU.
3. Siapkan stack exception dan objek subsistem.
4. Pasang pointer struktur ke `TPIDR_EL1`.
5. Verifikasi kembali pointer dan magic melalui accessor.
6. Pasang vector/dispatcher per-CPU.
7. Tandai CPU siap; baru setelah itu buka IRQ sesuai kebijakan kernel.

Urutan CPU sekunder:

1. Masuk melalui trampoline dengan IRQ/FIQ termask.
2. Dapatkan struktur per-CPU yang ditugaskan oleh CPU boot.
3. Ulangi langkah persiapan dan pemasangan pointer lokal.
4. Publikasikan status online dengan operasi release; CPU boot membaca status dengan acquire.
5. Baru izinkan scheduler mengirim pekerjaan atau interrupt yang menarget CPU tersebut.

Tidak boleh ada asumsi bahwa store pointer biasa sudah cukup untuk publikasi lintas CPU. Implementasi harus memakai primitive atomik dan barrier yang sesuai dengan model memori ARM64.

## Kontrak API yang akan dibuat

Phase 175 akan memperkenalkan API kecil dan dapat diuji host:

- inisialisasi struktur per-CPU dengan validasi argumen, alignment, magic, dan versi;
- pemasangan/pembacaan pointer CPU lokal melalui accessor AArch64;
- accessor host yang dapat diinjeksi untuk pengujian tanpa mengeksekusi instruksi privileged;
- validasi state siap sebelum dispatch;
- penolakan pointer null, salah alignment, magic/version salah, serta state belum siap.

API tidak boleh diam-diam jatuh kembali ke dispatcher global ketika state per-CPU tidak valid. Kegagalan harus fail-closed.

## Batasan SMP yang belum diselesaikan

State per-CPU tidak otomatis membuat scheduler SMP aman. Sebelum mengklaim SMP:

- scheduler global/run queue harus dilindungi lock yang sesuai atau dipisah menjadi run queue per-CPU;
- pemilihan task dan migrasi task harus memiliki aturan kepemilikan CPU;
- layanan syscall harus mengikuti address space/task yang sedang berjalan, bukan sekadar satu layanan tetap per CPU jika proses dapat berganti;
- timer dan GICv3 harus ditargetkan per-CPU;
- exception nesting dan stack harus diuji pada setiap CPU;
- startup dan shutdown CPU harus menangani timeout serta kegagalan publikasi.

## Kriteria penerimaan Phase 174

- Rancangan kepemilikan dan startup terdokumentasi.
- Tidak ada klaim implementasi SMP atau boot multi-CPU.
- Phase 175 memiliki API state per-CPU dan pengujian host.
- Phase 176 menghubungkan register `TPIDR_EL1` dan vector dispatch AArch64.
- Phase 177 baru menguji CPU sekunder dan interrupt lintas CPU melalui QEMU.

## Risiko yang harus diawasi

- `TPIDR_EL1` tertimpa oleh kode runtime/firmware atau assembly lain.
- Exception terjadi sebelum pointer per-CPU terpasang.
- Pointer router/service mengarah ke objek dengan masa hidup terlalu pendek.
- Status online dipublikasikan sebelum seluruh state siap.
- Menganggap dua objek konteks pada uji host setara dengan eksekusi paralel.
