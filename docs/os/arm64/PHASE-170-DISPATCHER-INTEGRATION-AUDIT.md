# Audit Integrasi Dispatcher Exception ARM64 — Phase 170

Status: **audit integrasi; bukan implementasi SMP**  
Basis pemeriksaan: `main` setelah PR #235.  
Tujuan: memastikan satu jalur exception tidak ditimpa registrasi subsistem lain dan membedakan fixture QEMU dari jalur boot produk.

## Ringkasan temuan

1. `exception.c` masih menyimpan satu pasangan global `active_handler` / `active_context`. Fungsi `nusantara_arm64_exception_set_handler()` mengganti pasangan itu tanpa membedakan pemilik.
2. `nusantara_arm64_user_syscall_init()` memasang handler syscall langsung ke dispatcher global.
3. `nusantara_arm64_irq_scheduler_init()` juga memasang handler scheduler langsung ke dispatcher global.
4. `nusantara_arm64_exception_router_init()` memasang router sebagai handler global dan meneruskan vector IRQ (5/9) serta SVC (8).
5. Belum ditemukan penggunaan `TPIDR_EL1` pada kode ARM64 yang diperiksa. Karena itu belum ada dasar untuk mengasumsikan register tersebut tersedia sebagai pointer state per-CPU.
6. `boot-main.c` saat ini melakukan validasi FDT dan bootstrap PMM, lalu mengeluarkan sentinel `NUSANTARA_ARM64_PMM_READY`. File ini belum memasang exception vector, router, scheduler IRQ, atau layanan syscall. Jadi jalur produksi OS belum membuktikan integrasi ketiga subsistem tersebut.

## Bukti dari fixture dan pengujian

| Fixture | Urutan/perilaku | Kesimpulan |
|---|---|---|
| `phase108-qemu.c` | Memasang vector → `user_syscall_init` → `exception_router_init`; router menjadi handler global terakhir dan meneruskan SVC ke handler syscall. | Pola router benar untuk fixture EL0 sederhana; IRQ diarahkan ke handler tak terduga. |
| `phase118-qemu.c` | Memasang vector dan `user_syscall_init`, tanpa router. | Fixture syscall mandiri; bukan bukti integrasi IRQ + syscall. |
| `phase123-qemu.c` | Menginisialisasi adapter proses dan `user_syscall_init`, tanpa `irq_scheduler_init` atau router. | Menguji multi-proses EL0 dalam satu CPU, bukan SMP atau integrasi IRQ scheduler. |
| Uji Phase 107 | Menguji router untuk vector 5, 9, dan 8. | Membuktikan routing unit, bukan urutan boot produk. |
| Uji Phase 104 | Menguji scheduler IRQ secara terpisah. | Tidak membuktikan router dan scheduler dipakai bersama pada satu boot. |

Catatan: “multi-proses” pada Phase 123 tidak sama dengan “multi-CPU/SMP”.

## Risiko yang harus ditutup

### A. Registrasi handler saling menimpa

Jika scheduler dipanggil setelah router, scheduler mengganti router. Jika syscall dipanggil setelah router, syscall mengganti router. Urutan yang benar pada Phase 108 hanya berlaku karena router dipasang terakhir. Kontrak ini belum diwujudkan sebagai API yang memaksa satu pemilik dispatcher.

### B. API inisialisasi mencampur konfigurasi subsistem dan registrasi global

Scheduler dan syscall seharusnya dapat menyiapkan konteks masing-masing tanpa mengambil alih exception entry point. Router kemudian menjadi satu-satunya pemilik registrasi arsitektural dan meneruskan exception ke subsistem yang tepat.

### C. State per-CPU belum ada

Tidak ada tabel CPU dispatch, accessor CPU aktif, publikasi state per-CPU, atau bukti kepemilikan `TPIDR_EL1` pada jalur runtime yang ditemukan. Jangan mengaktifkan SMP atau mengklaim isolasi exception per-CPU sebelum semua ini tersedia.

## Urutan implementasi yang diwajibkan

1. Tambahkan mode konfigurasi/prepare untuk scheduler IRQ dan syscall yang tidak memanggil `nusantara_arm64_exception_set_handler()`.
2. Pertahankan API lama sebagai adaptor kompatibilitas single-core selama migrasi, dengan dokumentasi bahwa ia mengambil alih dispatcher global.
3. Tambahkan fixture integrasi yang menyiapkan scheduler dan syscall terlebih dahulu, memasang router sekali, lalu membuktikan IRQ mencapai scheduler dan SVC mencapai syscall dalam proses uji yang sama.
4. Tambahkan pengujian negatif untuk memastikan subsistem yang sudah dikonfigurasi tidak diam-diam mengganti router.
5. Setelah integrasi single-core stabil, baru implementasikan state per-CPU, identitas CPU, publikasi state, dan protokol startup CPU sekunder.
6. Tambahkan QEMU multi-CPU yang mengirim IRQ dan SVC dari lebih dari satu CPU serta memverifikasi konteks tidak tertukar.

## Kriteria penerimaan

- Router adalah satu-satunya pemilik dispatcher exception pada konfigurasi kernel terpadu.
- Inisialisasi scheduler dan syscall tidak mengganti handler global ketika memakai mode prepare.
- Uji integrasi membuktikan IRQ dan SVC diarahkan ke subsistem yang tepat.
- Jalur boot produk secara eksplisit menginisialisasi vector, scheduler, syscall, dan router dalam urutan yang tervalidasi.
- State per-CPU belum dinyatakan selesai sampai pengujian multi-CPU QEMU lulus.
- Status single-core/SMP pada dokumentasi sesuai hasil pengujian, bukan sekadar keberadaan fixture.

## Batasan status

Phase 170 menyelesaikan audit integrasi dan menetapkan pekerjaan implementasi berikutnya. Ini **tidak** menambahkan dukungan SMP, tidak mengaktifkan CPU sekunder, dan tidak menyatakan ARM64 siap untuk perangkat nyata.
