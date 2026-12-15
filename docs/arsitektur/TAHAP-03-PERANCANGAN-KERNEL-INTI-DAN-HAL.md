# Tahap 3 — Perancangan Kernel Inti dan HAL NUSANTARA OS

**Status:** Selesai sebagai spesifikasi teknis; implementasi belum dibuktikan  
**Tanggal:** 14 Desember 2026  
**Target awal:** x86_64 pada QEMU, lalu perangkat fisik yang diuji per model.

> Dokumen ini menetapkan rancangan dan kriteria pengujian. Dokumen ini bukan bukti bahwa kernel, allocator, interrupt, HAL, atau driver telah berjalan.

## 1. Sasaran dan batas

Tahap ini merinci kontrak untuk:
1. titik masuk kernel dan Boot Handoff;
2. peta memori fisik, paging, dan allocator;
3. exception, interrupt, timer, dan pengendali interrupt;
4. antarmuka HAL x86_64;
5. penemuan perangkat dan lifecycle driver;
6. build freestanding, artefak, dan pengujian.

Di luar cakupan: klaim kernel siap produksi, seluruh driver perangkat, dukungan ARM64 tanpa port tersendiri, desktop grafis siap pakai, dan kompatibilitas aplikasi lintas ekosistem.

## 2. Keputusan teknis

| ID | Keputusan | Alasan |
|---|---|---|
| KRN-001 | x86_64 sebagai target bring-up pertama | Membatasi variasi platform awal. |
| KRN-002 | Kernel dibangun freestanding | Tidak bergantung pada libc atau runtime host saat berjalan. |
| KRN-003 | Bootloader menyerahkan kendali dalam long mode x86_64 | Menetapkan prasyarat entry yang dapat diuji. |
| KRN-004 | Boot Handoff berversi dan tervalidasi | Memisahkan ABI kernel dari detail privat bootloader. |
| KRN-005 | Alamat fisik dan virtual dibedakan dalam tipe/API | Mengurangi kesalahan pemetaan. |
| KRN-006 | Hanya rentang RAM usable tervalidasi masuk allocator | Reserved, firmware, MMIO, dan bad memory dikecualikan. |
| KRN-007 | Paging menerapkan pemisahan user/kernel dan W^X | Memperkuat isolasi memori. |
| KRN-008 | Exception CPU dipisahkan dari IRQ perangkat | Jalur penanganan dan pemulihannya berbeda. |
| KRN-009 | HAL mengabstraksikan timer, interrupt, dan operasi CPU | Subsistem generik tidak terikat chipset. |
| KRN-010 | Driver memiliki lifecycle dan resource eksplisit | Memudahkan diagnosis dan pengelolaan kegagalan. |
| KRN-011 | Single-core lebih dahulu; SMP setelah fondasi stabil | Mengurangi risiko race condition dini. |
| KRN-012 | Dukungan perangkat hanya diklaim berdasarkan bukti uji | QEMU dan perangkat fisik bukan bukti yang saling menggantikan. |

Perubahan keputusan harus disertai alasan, dampak ABI, migrasi, dan tes regresi.

## 3. Boot entry dan Boot Handoff

### 3.1 Prasyarat entry

- CPU berada pada long mode x86_64 dan paging aktif.
- Interrupt maskable dinonaktifkan sampai IDT dan pengendali interrupt siap.
- Bootloader menyediakan stack awal yang valid dan selaras sesuai ABI entry.
- Bootloader menyediakan struktur Boot Handoff, peta memori, informasi image kernel, serta metadata framebuffer/firmware bila tersedia.
- Kernel memvalidasi seluruh pointer, panjang, alignment, versi, dan rentang alamat sebelum dereference.
- Register yang digunakan untuk menyampaikan parameter harus didefinisikan oleh ABI bootloader; jangan mengandalkan register yang tidak dinyatakan.

### 3.2 Struktur konseptual

~~~c
struct NusantaraBootInfo {
    uint32_t magic;
    uint16_t version_major;
    uint16_t version_minor;
    uint32_t structure_size;
    uint32_t flags;

    uint64_t memory_map_phys;
    uint64_t memory_map_entries;
    uint64_t memory_map_entry_size;

    uint64_t kernel_phys_start;
    uint64_t kernel_phys_size;
    uint64_t kernel_virt_base;

    uint64_t framebuffer_info_phys;
    uint64_t firmware_table_info_phys;
    uint64_t command_line_phys;
    uint64_t command_line_size;
};
~~~

Nama dan layout tersebut adalah sketsa, bukan ABI final. Implementasi wajib memakai integer berukuran tetap, aturan alignment, endianness, dan ukuran struktur yang dibakukan.

Validasi wajib:
1. Periksa magic, versi mayor, ukuran struktur, dan flags.
2. Periksa overflow pada perkalian jumlah entri dengan ukuran entri.
3. Periksa alignment, batas alamat fisik, dan rentang semua pointer.
4. Deteksi overlap yang tidak diizinkan; tipe memori tak dikenal diperlakukan sebagai reserved.
5. Batasi panjang command line dan salin metadata penting ke memori kernel.
6. Jangan menganggap framebuffer atau tabel firmware sebagai RAM bebas.
7. Tolak versi mayor yang tidak didukung dengan pesan diagnostik.

### 3.3 Urutan inisialisasi

~~~text
Entry assembly
 -> simpan parameter boot
 -> siapkan stack dan state CPU minimum
 -> validasi Boot Handoff
 -> pasang GDT, IDT awal, dan jalur panic
 -> aktifkan pencatatan serial
 -> normalisasi peta memori
 -> inisialisasi allocator halaman
 -> pasang pemetaan kernel final
 -> inisialisasi timer dan interrupt controller
 -> kernel_main
~~~

Panic sebelum subsistem log siap harus memiliki fallback diagnostik yang tidak memicu triple fault berulang.

## 4. Memori fisik dan paging

### 4.1 Kategori peta memori

| Jenis rentang | Kebijakan |
|---|---|
| Usable RAM | Kandidat allocator setelah semua area aktif dikecualikan |
| Reserved firmware | Tidak dialokasikan |
| ACPI reclaimable | Ditahan sampai tabel yang diperlukan diproses/disalin |
| ACPI NVS | Tidak dialokasikan umum |
| MMIO/device memory | Dipetakan dengan atribut cache perangkat; bukan RAM allocator |
| Bad memory | Selalu dikecualikan |
| Kernel image | Dicadangkan dan dipetakan per segmen |
| Bootloader reclaimable | Dilepas hanya setelah tidak ada dependensi |
| Framebuffer | Resource khusus, bukan RAM bebas |

Normalisasi peta harus memvalidasi ukuran, overflow, urutan, overlap, alignment halaman, serta mempertahankan peta asli untuk diagnosis. Ukuran halaman dasar x86_64 adalah 4 KiB. Huge pages merupakan optimasi berikutnya.

### 4.2 Aturan paging

- Ruang alamat kernel dan proses dipisahkan.
- User tidak boleh membaca atau menulis halaman kernel.
- Kode: read + execute, tidak writable.
- Data, heap, dan stack: read + write, non-executable.
- MMIO dipetakan dengan cache policy yang sesuai dan tidak executable.
- Semua operasi map/unmap memvalidasi canonical address, alignment, hak akses, dan batas fisik.
- Perubahan page table yang berdampak pada CPU lain memerlukan TLB shootdown saat SMP aktif.
- Layout final harus mempertimbangkan canonical address x86_64 dan kemungkinan mitigasi keamanan berikutnya.

### 4.3 Skema virtual awal

| Wilayah | Tujuan | Hak akses |
|---|---|---|
| Kernel text | Kode kernel | Read + Execute |
| Kernel rodata | Konstanta | Read-only |
| Kernel data/bss | Data kernel | Read + Write |
| Kernel heap | Alokasi dinamis | Read + Write, NX |
| Direct map (opsional) | Akses RAM melalui offset | NX dan terbatas pada RAM valid |
| MMIO window | Register perangkat | Non-executable, cache khusus |
| User image | Kode proses | Read + Execute |
| User data/heap/stack | Data proses | Read + Write, NX; stack memiliki guard page |

Alamat final harus diputuskan bersama linker script dan diuji; tabel ini bukan izin untuk meng-hardcode layout yang belum diverifikasi.

## 5. Allocator halaman fisik

Antarmuka konseptual:

~~~c
typedef uint64_t phys_addr_t;

struct PageAllocation {
    phys_addr_t base;
    uint64_t page_count;
};

bool page_allocator_init(const struct MemoryRegion *regions,
                         size_t region_count);
bool page_alloc(uint64_t page_count,
                uint64_t alignment_pages,
                struct PageAllocation *out);
bool page_free(struct PageAllocation allocation);
~~~

Aturan:
- Hanya rentang usable yang telah dinormalisasi dapat dialokasikan.
- Mendukung jumlah halaman dan alignment yang eksplisit.
- Menolak alokasi nol, overflow, alignment tidak sah, dan rentang di luar batas.
- Mode debug mendeteksi double-free dan free atas halaman yang bukan milik allocator.
- Metadata allocator tidak boleh menimpa halaman yang sedang dipakai.
- Bitmap dapat menjadi implementasi awal; buddy allocator dievaluasi setelah baseline teruji.
- Kegagalan alokasi memakai kode galat eksplisit, bukan alamat nol sebagai pointer valid.

Tes: peta kosong/tunggal/multi-rentang, rentang overlap, overflow, alokasi/free berulang, fragmentasi, exhaustion, double-free, dan pembuktian bahwa reserved/MMIO/kernel image tidak pernah dialokasikan.

## 6. Exception, interrupt, dan timer

### 6.1 Exception CPU

IDT menangani exception x86_64 yang relevan. Log diagnostik mencakup vector, instruction pointer, code segment, flags, error code bila tersedia, dan register yang aman dibaca.

- Fault kernel yang tidak dapat dipulihkan berakhir pada panic terkontrol.
- Fault proses user kelak menjadi status terminasi proses, bukan panic kernel.
- NMI memiliki jalur khusus dan tidak menjalankan operasi yang dapat tidur.
- Double fault sebaiknya memiliki stack khusus melalui TSS/IST.
- Handler membedakan exception yang memiliki error code dan yang tidak.

### 6.2 IRQ perangkat

- Handler top-half sesingkat mungkin: akui interrupt, ambil status minimum, jadwalkan pekerjaan lanjutan.
- Tidak melakukan operasi blocking atau alokasi yang dapat tidur di hard interrupt context.
- IRQ tak dikenal/spurious dicatat dengan pembatasan frekuensi.
- Mask/unmask dan end-of-interrupt dilakukan melalui abstraksi controller.
- Interrupt sharing memerlukan identifikasi sumber.

### 6.3 Pengendali interrupt

- PIC 8259 hanya fallback untuk platform uji tertentu.
- Local APIC menangani interrupt lokal CPU.
- I/O APIC atau mekanisme platform setara merutekan interrupt perangkat bila tersedia.
- Konfigurasi dan override sumber interrupt diambil dari ACPI/firmware yang telah divalidasi.
- MSI/MSI-X ditambahkan bersama dukungan PCI dan pengujian yang sesuai.

Jangan menganggap semua konfigurasi QEMU dan PC identik.

### 6.4 Timer

HAL menyediakan monotonic clock dan timer one-shot/deadline jika didukung. Prioritas sumber:
1. TSC deadline setelah fitur CPU dan konfigurasi platform diverifikasi.
2. APIC timer sebagai jalur umum.
3. PIT sebagai fallback bring-up terbatas.

Waktu monotonic tidak boleh mundur. Konversi tick harus menghindari overflow dan diuji pada frekuensi berbeda. Jam kalender merupakan layanan terpisah.

## 7. HAL x86_64

Kelompok operasi minimum:

| Kelompok | Operasi | Implementasi |
|---|---|---|
| CPU | deteksi fitur, identitas CPU, kontrol interrupt lokal, idle | arch/x86_64 |
| Paging | kontrol page table, TLB invalidate, atribut halaman | arch/x86_64 |
| Interrupt | registrasi vector, mask/unmask, EOI, routing | HAL/controller |
| Timer | monotonic counter, arm/cancel deadline | HAL/timer driver |
| Port I/O | akses port yang dibatasi | arch/x86_64 |
| MMIO | map/unmap dengan cache attribute | memory manager/HAL |
| SMP | start CPU sekunder, mailbox, IPI | tahap lanjutan |
| Firmware | metadata ACPI/UEFI tervalidasi | platform layer |

Aturan HAL:
- Setiap operasi mengembalikan status/galat yang dapat diperiksa.
- Konteks pemanggilan harus dinyatakan: boot, process, atau interrupt context.
- Tidak memanggil layanan firmware yang sudah tidak sah setelah boot services dihentikan.
- MMIO memerlukan panjang dan rentang yang tervalidasi.
- Detail CPU khusus tidak bocor ke subsistem generik.
- API HAL memiliki versi dan tes kontrak.

## 8. Penemuan perangkat dan kontrak driver

### 8.1 Discovery

1. Validasi tabel platform dan konfigurasi bus.
2. Enumerasi PCI/PCIe sebagai jalur awal PC.
3. Identifikasi vendor, device, class, subclass, dan programming interface.
4. Cocokkan perangkat dengan driver terdaftar.
5. Validasi BAR, ukuran resource, interrupt, dan kemampuan DMA.
6. Berikan resource melalui device manager.
7. Jalankan probe/inisialisasi dengan timeout.
8. Catat perangkat tak didukung tanpa menghentikan boot.

Parser ACPI/PCI membatasi panjang tabel, memeriksa struktur/checksum, dan menolak pointer di luar rentang sah.

### 8.2 Lifecycle driver

~~~text
DISCOVERED -> MATCHED -> RESOURCES_ASSIGNED
 -> INITIALIZING -> READY -> QUIESCING -> STOPPED

INITIALIZING -> FAILED
READY -> FAILED (isolasi dan pelaporan)
~~~

Descriptor driver konseptual:

~~~c
struct NusantaraDriverDescriptor {
    uint32_t abi_major;
    uint32_t abi_minor;
    const char *name;
    bool (*match)(const struct DeviceIdentity *identity);
    int (*probe)(struct Device *device);
    int (*start)(struct Device *device);
    void (*stop)(struct Device *device);
    int (*remove)(struct Device *device);
};
~~~

Ini sketsa lifecycle, bukan ABI final atau API aplikasi. Implementasi harus menentukan kepemilikan string, panjang, validasi pointer, aturan concurrency, dan kode galat.

### 8.3 Resource dan DMA

- Driver hanya menerima resource yang dialokasikan device manager.
- MMIO dipetakan dengan cache attribute yang benar.
- DMA memakai API pemetaan buffer, batas alamat, alignment, dan sinkronisasi cache eksplisit.
- IOMMU digunakan bila tersedia dan telah didukung; tanpa IOMMU, driver DMA memerlukan tingkat kepercayaan lebih tinggi.
- Timeout, reset, dan kegagalan perangkat memiliki jalur pemulihan.

## 9. Struktur kode yang disarankan

~~~text
kernel/
  arch/x86_64/
    boot/ cpu/ gdt/ idt/ interrupt/ paging/ smp/
  core/
    boot/ panic/ scheduler/ sync/ syscall/
  mm/
    physical/ virtual/ heap/
  hal/
    include/ x86_64/
  drivers/
    bus/pci/ interrupt/ timer/ serial/
  include/
    kernel/ abi/
boot/
  loader/ protocol/
tests/
  kernel/ memory/ interrupt/ hal/ boot/
docs/
  arsitektur/
~~~

Struktur ini adalah target logis. Inventaris source dan dependensi harus dilakukan sebelum membuat direktori atau memindahkan kode. Jangan menduplikasi atau menghapus subsistem lama tanpa audit dan tes regresi.

## 10. Build freestanding dan artefak

Build kernel harus:
- memakai target x86_64 freestanding;
- tidak bergantung pada host libc, dynamic loader, atau runtime host;
- memakai linker script yang menentukan entry point, segmen, alignment, dan simbol batas image;
- mencatat versi compiler, linker, assembler, dan build system;
- gagal pada simbol tak terdefinisi yang tidak diizinkan atau segmen ELF yang tidak sesuai;
- dapat diulang melalui CI dengan toolchain yang dipatok.

Opsi compiler yang perlu dievaluasi sesuai toolchain:
~~~text
-ffreestanding
-fno-stack-protector (hanya jika runtime canary belum tersedia)
-fno-pic / -fno-pie (jika layout mengharuskan)
-mno-red-zone
-mgeneral-regs-only (untuk jalur yang belum mengelola state SIMD)
-Wall -Wextra -Werror (dengan pengecualian yang ditinjau)
~~~

Jangan menyalin opsi tanpa memeriksa compiler dan ABI. Setiap bukti build harus menyertakan log, versi toolchain, ELF header, machine type, entry point, program headers, linker map, simbol penting, hash artefak, serta log QEMU bila boot diuji.

Build sukses bukan bukti boot sukses. Boot QEMU bukan bukti dukungan perangkat fisik.

## 11. Matriks pengujian dan gerbang penerimaan

| ID | Pengujian | Bukti wajib |
|---|---|---|
| T3-01 | Boot Handoff sah | Field tervalidasi dan tercatat |
| T3-02 | Handoff rusak/versi mayor asing | Ditolak tanpa dereference pointer liar |
| T3-03 | Normalisasi peta memori | Terurut, overlap ditangani, reserved dikecualikan |
| T3-04 | Allocator halaman | Alokasi/free, alignment, exhaustion, double-free |
| T3-05 | Paging/proteksi | Pemetaan valid dan penolakan akses user ke kernel |
| T3-06 | Exception | Fault uji ditangani/panic terkontrol |
| T3-07 | IRQ dan EOI | IRQ uji dihitung dan tidak macet |
| T3-08 | Timer monotonic | Tidak mundur; deadline dipicu dalam toleransi |
| T3-09 | HAL contract | Unit test dan uji implementasi x86_64 terpisah |
| T3-10 | Device discovery | Perangkat dikenal/tidak dikenal tanpa crash |
| T3-11 | Artefak build | ELF x86_64, entry, dan segmen sesuai |
| T3-12 | Boot QEMU | Sentinel nyata muncul pada log serial |
| T3-13 | Uji negatif resource | MMIO/reserved/bad memory tidak dialokasikan |
| T3-14 | Reproducibility | CI mengulang build dan tes dengan toolchain tercatat |

### Checklist status

- [x] Kontrak boot dan validasi handoff dirancang.
- [x] Kategori peta memori dan normalisasi ditetapkan.
- [x] Kebijakan paging dan proteksi ditetapkan.
- [x] Antarmuka konseptual allocator dirumuskan.
- [x] Model exception, interrupt, timer, dan controller ditetapkan.
- [x] Batas HAL dan kelompok operasinya didefinisikan.
- [x] Discovery, lifecycle, resource, dan DMA driver dirancang.
- [x] Build freestanding dan bukti artefak ditetapkan.
- [x] Matriks tes dan kriteria penerimaan disusun.
- [ ] Implementasi kernel/HAL dibangun dan diuji.
- [ ] Boot QEMU dengan sentinel nyata dibuktikan.
- [ ] Dukungan perangkat fisik dibuktikan per model.

Sembilan butir pertama adalah hasil dokumentasi Tahap 3. Tiga butir terakhir tetap terbuka dan tidak boleh dicentang berdasarkan rancangan saja.

## 12. Risiko utama

| Risiko | Mitigasi |
|---|---|
| ABI bootloader dan kernel berbeda | Versi handoff, tes validasi, contoh bootloader |
| Peta memori salah | Normalisasi konservatif dan tes negatif |
| Paging tidak aman | Tes proteksi user/kernel dan W^X |
| IRQ tidak diakui | Abstraksi controller, watchdog, log terbatas |
| Timer tidak stabil | Deteksi sumber dan tes monotonic |
| DMA merusak memori | API DMA, IOMMU bila tersedia, audit driver |
| Toolchain tidak konsisten | Pin versi dan CI reproducible |
| SMP terlalu dini | Single-core bring-up lebih dahulu |

## 13. Keputusan yang harus dikunci sebelum coding

1. Bahasa implementasi kernel dan pembagian assembly dengan bahasa tingkat tinggi.
2. Bootloader konkret dan format image.
3. Linker layout, higher-half, dan strategi direct map.
4. Algoritma allocator awal.
5. Versi awal ABI driver dan syscall.
6. Mesin QEMU serta perangkat PCI baseline.

Keputusan dibuat setelah inventaris source dan toolchain aktual, bukan berdasarkan asumsi.

## 14. Status dan gerbang Tahap 4

**Tahap 3 selesai pada tingkat rancangan dan spesifikasi teknis.** Belum ada klaim bahwa kode kernel baru dibuat, allocator berjalan, interrupt teruji, driver tersedia, atau OS berhasil boot.

Tahap 4 yang disarankan adalah **fondasi implementasi kernel x86_64**: audit source dan toolchain yang ada, pilih boot protocol, siapkan build freestanding dan linker script, implementasikan entry point serta serial logging, lalu buktikan boot QEMU minimum. Jangan membangun scheduler, driver kompleks, atau desktop sebelum kernel minimal dapat dibangun dan boot secara terukur.
