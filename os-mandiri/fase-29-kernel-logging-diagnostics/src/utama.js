import { buatLayananLogKernel } from './kernel-log.js';

const tersimpan = [];
const log = buatLayananLogKernel({
  kapasitas: 8,
  jam: () => '2026-12-14T12:00:00.000Z',
  sink: async batch => {
    tersimpan.push(...batch);
    return { valid: true };
  }
});

log.catat('INFO', 'Kernel NUSANTARA mulai', { subsistem: 'boot' });
log.catat('DEBUG', 'Memeriksa tabel interrupt', { arsitektur: 'x86_64' });
log.catat('WARN', 'Driver jaringan belum tersedia', { perangkat: 'PCIe' });
log.sinkPanic()({
  teks: 'NUSANTARA OS — KERNEL PANIC',
  report: {
    id: 'NUS-CRASH-DEMO',
    jenis: 'KERNEL_PANIC',
    penyebab: 'Invalid Opcode',
    diagnostik: ['Exception diterima dari IDT', 'Kernel menghentikan operasi']
  }
});

const flush = await log.flush();
const verification = log.verifikasi();
if (!flush.valid || flush.status !== 'TERSIMPAN' || !verification.valid || tersimpan.length !== 4) {
  throw new Error('Demonstrasi layanan log kernel gagal.');
}
console.log(JSON.stringify({
  status: 'VALID',
  fase: 29,
  jumlahLog: log.status().jumlah,
  tersimpan: tersimpan.length,
  panicDicatat: log.ambil({ minLevel: 'FATAL' }).jumlah,
  verifikasi: verification.valid
}));
