import fs from 'node:fs';
import { buatPencatatLog, buatDiagnostikPerangkat, buatJembatanKesalahan } from './logging.js';
import { buatPencatatKesalahan, buatPengelolaPanic, buatPenanganKesalahan } from '../../fase-07-penanganan-kesalahan/src/kesalahan.js';

const konfigurasi = JSON.parse(fs.readFileSync(new URL('../konfigurasi/logging.json', import.meta.url), 'utf8'));
const log = buatPencatatLog({ kapasitas: konfigurasi.kebijakan.kapasitasBuffer });
const pencatatKesalahan = buatPencatatKesalahan();
const panic = buatPengelolaPanic();
const penangan = buatPenanganKesalahan({ pencatat: pencatatKesalahan, panic });
const jembatan = buatJembatanKesalahan({ penanganKesalahan: penangan, pencatatLog: log });
const diagnostik = buatDiagnostikPerangkat(log);
const contoh = [
  log.catat({ tingkat: 'INFO', komponen: 'kernel', kodeEvent: 'KERNEL_MULAI', pesan: 'Layanan pencatatan NUSANTARA OS dimulai.' }),
  log.catat({ tingkat: 'DEBUG', komponen: 'memori', kodeEvent: 'MEMORI_PETA_SIAP', pesan: 'Peta memori simulasi telah diperiksa.', cpuId: 0 }),
  log.catat({ tingkat: 'INFO', komponen: 'interupsi', kodeEvent: 'INTERRUPT_SIAP', pesan: 'Kontrak pengelolaan interupsi siap.' }),
  diagnostik.catatStatus({ nama: 'Pengendali penyimpanan', status: 'siap', pesan: 'Perangkat terdeteksi pada simulasi.' }),
  jembatan.tangani({ kode: 'KERNEL_FATAL', tingkat: 'fatal', kategori: 'kernel', pesan: 'Kondisi kernel simulasi tidak dapat dipulihkan.' }, '2026-12-14T00:00:00.000Z')
];
const berhasil = contoh.every(x => x.valid) && panic.status().panicAktif && log.cari({ tingkat: 'FATAL' }).length === 1;
console.log(JSON.stringify({ produk: konfigurasi.produk, fase: konfigurasi.fase, status: berhasil ? 'VALID' : 'TIDAK_VALID',
  jumlahContoh: contoh.length, statistik: log.statistik(), statusPanic: panic.status(),
  batas: 'kontrak dan simulasi ruang pengguna; belum terhubung ke konsol serial, ISR, driver nyata, atau penyimpanan persisten' }, null, 2));
if (!berhasil) process.exitCode = 1;
