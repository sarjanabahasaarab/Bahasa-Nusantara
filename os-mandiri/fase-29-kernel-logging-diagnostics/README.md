# Phase 29 — Kernel Logging & Diagnostic Event Journal

Layanan pencatatan kejadian kernel NUSANTARA OS. Fase ini menyediakan satu jalur log terstruktur yang dapat dipakai oleh pengelola exception dan panic pada Phase 27–28.

## Kemampuan
- Tingkat log TRACE, DEBUG, INFO, WARN, ERROR, dan FATAL.
- ID dan nomor urut monotonik untuk setiap kejadian.
- Buffer melingkar dengan kapasitas terbatas dan penghitung kejadian yang terbuang.
- Waktu yang dapat diinjeksi agar pengujian deterministik.
- Penyaringan berdasarkan tingkat minimum, nomor urut, serta pencarian teks.
- Redaksi otomatis untuk kata sandi, token, rahasia, kredensial, dan private key.
- Pembatasan kedalaman, jumlah properti, panjang teks, dan siklus objek saat normalisasi.
- Subscriber untuk pemantauan langsung; kegagalan subscriber tidak menghentikan pencatatan.
- Sink backend opsional dengan operasi flush yang mempertahankan batch jika penyimpanan gagal.
- Adapter tampilan Phase 28 agar Kernel Panic ikut dicatat sebagai FATAL.
- Ekspor JSON, statistik, audit ringkas, dan pemeriksaan konsistensi.

## Contoh
```js
import { buatLayananLogKernel } from './src/kernel-log.js';

const log = buatLayananLogKernel({ kapasitas: 256 });
log.catat('INFO', 'Kernel siap', { subsistem: 'boot' });
log.catat('WARN', 'Perangkat belum memiliki driver', { vendorId: '1234' });

console.log(log.ambil({ minLevel: 'WARN' }));
```

## Integrasi Phase 28
```js
import { buatLayananLogKernel } from '../fase-29-kernel-logging-diagnostics/src/kernel-log.js';

const log = buatLayananLogKernel();
const tampilkanPanic = log.sinkPanic();
// Pasang sebagai callback tampilkanLayar pada buatPengelolaPanicKernel.
const panic = buatPengelolaPanicKernel({ tampilkanLayar: tampilkanPanic });
```

## Pengujian
```sh
node --test os-mandiri/fase-29-kernel-logging-diagnostics/test/kernel-log.test.js
node os-mandiri/fase-29-kernel-logging-diagnostics/src/utama.js
```

## Batas implementasi
Ini layanan log tingkat perangkat lunak yang berjalan di Node.js untuk pengembangan dan pengujian. Belum ada serial port/UART native, framebuffer console, lock-free per-CPU ring buffer, interrupt-safe logging, panic logging tanpa alokasi, filesystem journaling, atau jaminan persistensi saat listrik mati. Sink hanya kontrak callback; backend perangkat keras dan filesystem harus disediakan oleh fase integrasi berikutnya.
