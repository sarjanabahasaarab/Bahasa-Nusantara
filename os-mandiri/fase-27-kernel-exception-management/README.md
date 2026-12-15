# Phase 27 — Kernel Exception Management

Pengelola exception CPU x86_64 terpusat yang terhubung ke antarmuka handler IDT Phase 26.

## Fitur
- Metadata 32 exception arsitektur x86_64.
- Registrasi 32 handler exception ke IDT.
- Klasifikasi Kernel Mode dan User Mode berdasarkan CS/RPL atau flag mode.
- Isolasi proses pengguna melalui callback karantina dan terminasi.
- Kernel Panic untuk exception Kernel Mode; tidak menganggap exception kernel aman dipulihkan.
- Diagnostik trap frame: vector, error code, RIP, RSP, RFLAGS, CS/SS, register umum, dan CR2.
- Decode bit Page Fault serta callback integrasi ke Phase 15.
- Buffer diagnostik dan audit terbatas, statistik, verifikasi konsistensi.
- Kegagalan callback ditangani fail-closed dan dilaporkan.

## Uji
\`\`\`sh
node --test os-mandiri/fase-27-kernel-exception-management/test/exception-manager.test.js
node os-mandiri/fase-27-kernel-exception-management/src/utama.js
\`\`\`

## Integrasi
\`\`\`js
import { buatPengelolaExceptionKernel } from './src/exception-manager.js';
const exception = buatPengelolaExceptionKernel({
  idt, // objek IDT Phase 26
  karantinaProses: async ({ pid }) => pengelolaProses.karantina(pid),
  akhiriProses: async ({ pid }) => pengelolaProses.hentikan(pid),
  penangananPageFault: async ({ frame, detail }) => pageFault.tanganiFault({
    pid: frame.metadata.pid,
    alamat: Number(detail.alamatFault),
    operasi: detail.tulis ? 'tulis' : 'baca',
    mode: detail.modePengguna ? 'pengguna' : 'kernel'
  })
});
exception.daftarkanKeIDT();
\`\`\`

Callback proses dan page fault bersifat opsional. Namun, tanpa callback `akhiriProses`, manager menolak mengklaim proses telah dihentikan dan mengembalikan status `ISOLASI_TIDAK_TERSEDIA`. Integrator wajib memasang callback process manager agar isolasi memiliki efek nyata. Untuk page fault, integrator wajib memastikan konversi alamat dan konteks sesuai batas integer modul Phase 15.

## Batas implementasi
Ini model perangkat lunak, bukan handler CPU native. Belum tersedia assembly exception entry/exit, trap-frame native, pembacaan CR2/RIP/RSP aktual, scheduler context switch, teardown address space, pemulihan MMU, IRETQ, panic screen, stack trace native, watchdog, atau pengujian perangkat fisik. Callback hanya mewakili titik integrasi yang harus disambungkan ke kernel native.
