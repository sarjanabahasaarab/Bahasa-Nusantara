# Phase 28 — Kernel Panic & Crash Diagnostics

Pengelola crash dan kernel panic NUSANTARA OS. Dirancang sebagai lapisan di atas Phase 27.

## Fitur
- Laporan crash JSON berversi dengan ID unik.
- Layar Kernel Panic tekstual yang dapat dikirim ke backend display.
- Snapshot exception, register umum, RIP, RSP, RFLAGS, CR2, konteks, dan diagnostik.
- Penyimpanan melalui callback backend dan status keberhasilan/kegagalan.
- Ekspor laporan JSON dan buffer laporan terbatas.
- Redaksi otomatis field yang berpotensi rahasia.
- Pemeriksaan integritas FNV-1a-64 untuk deteksi perubahan tidak sengaja.
- Kebijakan restart kernel ditolak secara default; harus ada izin eksplisit dan callback platform.
- Statistik, audit, serta verifikasi.

## Integrasi dengan Phase 27
\`\`\`js
import { buatPengelolaExceptionKernel } from '../fase-27-kernel-exception-management/src/exception-manager.js';
import { buatPengelolaPanicKernel } from './src/panic-manager.js';

const panic = buatPengelolaPanicKernel({
  simpanLaporan: async ({ id, laporan }) => filesystem.simpan('/sistem/crash/' + id + '.json', laporan),
  tampilkanLayar: async ({ teks }) => consoleKernel.tampilkanPanic(teks)
});
const exception = buatPengelolaExceptionKernel({
  idt,
  akhiriProses: ({ pid }) => processManager.hentikan(pid),
  karantinaProses: ({ pid }) => processManager.karantina(pid),
  panicKernel: async ({ frame, diagnostik }) => panic.tangani({
    mode: 'KERNEL', penyebab: diagnostik.status,
    exception: { vector: frame.vector, nama: frame.nama, errorCode: frame.errorCode, mode: 'KERNEL', frame },
    diagnostik: [diagnostik]
  })
});
exception.daftarkanKeIDT();
\`\`\`

## Uji
\`\`\`sh
node --test os-mandiri/fase-28-kernel-panic-crash-diagnostics/test/panic-manager.test.js
node os-mandiri/fase-28-kernel-panic-crash-diagnostics/src/utama.js
\`\`\`

## Batas implementasi
Model perangkat lunak. Layar panic masih teks callback, bukan framebuffer/GPU console native. Penyimpanan bergantung backend; belum ada crash partition, journaling, atau persistensi saat listrik mati. Restart hanya permintaan callback, bukan reboot nyata. Snapshot register/stack berasal dari data sintetis pemanggil; belum ada native stack unwinder atau CPU register capture. FNV-1a-64 bukan hash kriptografis.
