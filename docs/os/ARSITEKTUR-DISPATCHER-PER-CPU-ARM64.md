# Rancangan Dispatcher Exception dan Syscall ARM64 Per-CPU

Status: **rancangan; belum diimplementasikan**  
Cakupan: ARM64 EL1/EL0, exception vector, syscall SVC, scheduler, dan persiapan SMP.

## 1. Temuan saat ini

Implementasi ARM64 saat ini menyimpan state dispatcher dalam variabel global:

- `exception.c`: `active_handler` dan `active_context`.
- `user-syscall.c`: `active_ops` dan `active`.

API `nusantara_arm64_exception_set_handler()` juga dapat mengganti handler yang aktif. Beberapa subsistem memakai API ini untuk memasang router atau scheduler. Karena itu, mengganti implementasi secara langsung dengan larangan registrasi kedua berisiko mematahkan integrasi yang sudah ada.

Model global tersebut hanya boleh dianggap sebagai model bootstrap/satu dispatcher. Belum ada bukti bahwa state ini aman untuk dispatch serentak dari beberapa CPU.

## 1A. Inventarisasi pemanggil yang sudah ditemukan

Pemeriksaan source pada branch `main` menemukan beberapa pemilik registrasi yang berbeda:

| Komponen | Perilaku saat ini | Implikasi |
|---|---|---|
| `user-syscall.c` | `nusantara_arm64_user_syscall_init()` memasang `nusantara_arm64_user_syscall_handle_exception` dengan konteks `active_ops`. | Dapat menggantikan handler subsistem lain jika dipanggil setelahnya. |
| `exception-router.c` | Router menyimpan handler IRQ dan syscall, lalu mendaftarkan dirinya sebagai handler global. | Ini kandidat pemilik dispatcher tunggal, tetapi harus dipakai konsisten oleh semua jalur boot. |
| `irq-scheduler.c` | Inisialisasi scheduler mendaftarkan `nusantara_arm64_irq_scheduler_handle_exception` langsung sebagai handler global. | Dapat menggantikan router jika keduanya diinisialisasi pada jalur yang sama. |
| `phase113-qemu.c` dan `phase117-qemu.c` | Uji boot mandiri memasang handler lokal masing-masing. | Cocok untuk fixture QEMU khusus, bukan bukti integrasi multi-subsistem. |
| Pengujian fase 103 | Menguji penggantian handler dan penghapusan handler. | Kontrak API saat ini memang mengizinkan registrasi ulang; perubahan harus menjaga atau secara sengaja memigrasikan kontrak ini. |

Pengujian fase 107 menguji router untuk membedakan IRQ dan SVC. Pengujian fase 104 menguji scheduler IRQ melalui dispatcher. Keduanya menguji komponen secara terpisah; belum membuktikan bahwa router, scheduler, dan syscall terhubung sebagai satu rantai yang konsisten pada satu boot kernel.

**Kesimpulan audit:** sebelum menambahkan state per-CPU, tetapkan satu pemilik dispatcher di setiap konfigurasi boot. Router perlu meneruskan IRQ ke scheduler dan SVC ke dispatcher syscall, bukan membiarkan subsistem mendaftarkan handler global secara bergantian. Jalur uji khusus yang sengaja memakai handler lokal harus diberi batas yang jelas agar tidak disalahartikan sebagai konfigurasi kernel produksi.

## 2. Sasaran desain

1. Setiap CPU memiliki dispatcher exception yang eksplisit.
2. Pasangan handler dan konteks selalu dibaca sebagai satu konfigurasi yang konsisten.
3. Jalur exception tidak mengambil mutex, tidak melakukan alokasi memori, dan tidak menunggu CPU lain.
4. Objek konteks hidup selama masih mungkin dipanggil oleh CPU mana pun.
5. CPU sekunder tidak menerima interrupt atau memasuki EL0 sebelum state per-CPU siap.
6. Peralihan frame scheduler tetap mengembalikan frame yang valid dan selaras 16 byte.

## 3. Model data yang diusulkan

Gunakan satu objek state tetap untuk setiap CPU, dialokasikan pada memori kernel yang tidak dapat dipindah:

```c
typedef struct nusantara_arm64_cpu_dispatch {
    nusantara_arm64_exception_handler_fn handler;
    void *handler_context;
    uint32_t cpu_id;
    uint32_t initialized;
} nusantara_arm64_cpu_dispatch_t;
```

Tabel objek per-CPU harus memiliki jumlah maksimum CPU yang ditentukan oleh konfigurasi platform. Objek dan konteks callback tidak boleh berada di stack fungsi inisialisasi.

Untuk memperoleh state CPU aktif, gunakan mekanisme identitas CPU yang ditetapkan oleh port ARM64. `TPIDR_EL1` dapat dipakai sebagai penunjuk state per-CPU hanya setelah dipastikan tidak sedang dipakai oleh subsistem lain dan diinisialisasi pada setiap CPU sebelum exception diaktifkan. Jangan membaca indeks CPU dari register atau alamat yang belum dipastikan valid.

## 4. Aturan publikasi dan masa hidup

- CPU bootstrap menyiapkan objek state dan konteks callback terlebih dahulu.
- Isi semua field sebelum menandai state siap.
- Publikasikan penunjuk per-CPU dengan urutan memori release; pembaca memakai acquire, atau gunakan mekanisme arsitektur yang setara dan terdokumentasi.
- CPU sekunder baru boleh menerima IRQ/SVC setelah state miliknya siap.
- Jangan mengubah pasangan handler/konteks ketika dispatch mungkin sedang berjalan.
- Jika penggantian handler diperlukan, gunakan konfigurasi immutable baru dan protokol quiescence/RCU yang benar. Jangan sekadar menulis dua pointer global secara terpisah.
- Jangan membebaskan konteks lama sampai seluruh CPU dipastikan tidak lagi menggunakannya.

Jalur exception tidak boleh memakai spinlock yang dapat deadlock ketika exception terjadi saat pemegang lock sedang berjalan pada CPU yang sama.

## 5. Kompatibilitas API dan migrasi

Migrasi dilakukan bertahap agar integrasi yang ada tidak rusak:

1. Inventarisasi seluruh pemanggil `nusantara_arm64_exception_set_handler()` dan tentukan siapa pemilik dispatcher akhir.
2. Tambahkan API eksplisit untuk menyiapkan state per-CPU dan memasang handler pada state tersebut.
3. Ubah router exception menjadi pemilik tunggal yang memanggil handler subsistem berdasarkan jenis exception; syscall dan IRQ tidak saling menimpa registrasi global.
4. Pertahankan API lama hanya sebagai adaptor CPU bootstrap selama masa transisi. Adaptor harus menolak penggunaan di luar CPU bootstrap atau mode single-core yang didokumentasikan.
5. Setelah seluruh pemanggil dimigrasikan, hapus state global lama.

Inisialisasi syscall harus menjadi bagian dari konfigurasi dispatcher CPU, bukan menimpa handler exception yang dipasang oleh scheduler atau router.

## 6. Kontrak keamanan jalur syscall

- Validasi frame dan nomor syscall sebelum membaca argumen.
- Validasi seluruh rentang memori pengguna sebelum dereferensi.
- Konteks proses harus berasal dari state CPU/proses yang sedang berjalan, bukan variabel global yang dapat tertukar.
- Hasil syscall harus mengikuti ABI signed 64-bit yang sudah ditetapkan.
- Callback `exit_frame` dan `yield_frame` hanya boleh mengembalikan frame milik task yang sah, telah disiapkan, dan selaras 16 byte.
- Peralihan address space harus diselesaikan sebelum frame task baru dipulihkan dengan ERET.

## 7. Tahapan implementasi dan pengujian

### Tahap A — inventarisasi (sebelum perubahan kode)

- Cari semua pemanggil API registrasi handler.
- Catat urutan boot, pemasangan vector, inisialisasi router, scheduler, syscall, dan pelepasan CPU sekunder.
- Pastikan kepemilikan `TPIDR_EL1` dan sumber identitas CPU pada tiap target.

### Tahap B — kontrak single-core yang eksplisit

- Dokumentasikan bahwa implementasi global saat ini hanya untuk satu CPU.
- Tambahkan pengujian bahwa konfigurasi handler/konteks yang tidak lengkap ditolak.
- Uji urutan inisialisasi router, scheduler, dan syscall agar tidak saling menimpa.

### Tahap C — state per-CPU

- Implementasikan tabel state per-CPU dan accessor yang tervalidasi.
- Publikasikan state sebelum CPU sekunder dilepas.
- Uji dua CPU dengan handler dan konteks berbeda; setiap CPU harus selalu memanggil konteksnya sendiri.

### Tahap D — validasi QEMU dan perangkat

- Jalankan QEMU ARM64 dengan satu CPU dan beberapa CPU.
- Kirim SVC dan IRQ pada setiap CPU.
- Uji pergantian task, yield, exit, fault, serta interrupt bersamaan.
- Jalankan stress test berulang dan verifikasi tidak ada konteks lintas CPU yang tertukar.
- Uji perangkat ARM64 nyata sebelum mengklaim dukungan SMP produksi.

## 8. Kriteria penerimaan

- Tidak ada handler/konteks global yang dipakai bersama pada jalur dispatch SMP.
- Setiap CPU memiliki state terinisialisasi sebelum menerima exception.
- Tidak ada lock blocking atau alokasi pada jalur exception.
- Uji dua CPU membuktikan isolasi konteks.
- Uji QEMU satu CPU dan multi-CPU lulus.
- Dokumentasi status dukungan single-core/SMP sesuai bukti pengujian.

## 9. Status saat ini

Rancangan ini **bukan bukti bahwa SMP sudah didukung**. Sampai tahap C dan D selesai, dispatcher ARM64 harus diperlakukan sebagai belum tersertifikasi untuk penggunaan SMP. Jangan mengaktifkan CPU sekunder hanya berdasarkan keberhasilan boot satu CPU.
