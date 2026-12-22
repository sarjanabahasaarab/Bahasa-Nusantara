import {
  buatDispatcherIPCNativeV1,
  type EntriAuditIPCNativeV1,
} from '../../src/host/dispatcher-ipc-layanan-sistem-native-v1';

const sesi = { idSesi: 'sesi-uji-0001', subjek: 'pengguna-uji' };
const permintaan = {
  tipe: 'sistem:permintaan',
  versiProtokol: 1,
  id: 'uji_515',
  layanan: 'jaringan',
  metode: 'daftarPerangkat',
  argumen: [],
};

function pastikan(kondisi: boolean, pesan: string): void {
  if (!kondisi) throw new Error(pesan);
}

async function main(): Promise<void> {
  let jumlah = 0;
  const cek = (kondisi: boolean, pesan: string) => { pastikan(kondisi, pesan); jumlah++; };
  const audit: EntriAuditIPCNativeV1[] = [];
  let jumlahEksekusi = 0;
  const dasar = {
    bacaSesiTepercaya: async () => sesi,
    izinkan: async () => true,
    eksekusi: async () => { jumlahEksekusi++; return { perangkat: [] }; },
    tulisAudit: async (entri: EntriAuditIPCNativeV1) => { audit.push(entri); },
    sekarang: () => new Date('2026-12-22T00:00:00.000Z'),
  };

  const normal = await buatDispatcherIPCNativeV1(dasar).tangani(permintaan);
  cek(normal.berhasil, 'Permintaan berizin dieksekusi');
  cek(jumlahEksekusi === 1, 'Eksekutor hanya dipanggil satu kali');
  cek(audit.map(x => x.status).join(',') === 'dimulai,berhasil', 'Audit awal dan hasil dicatat');
  cek(audit.every(x => x.idSesi === sesi.idSesi && x.subjek === sesi.subjek), 'Audit memakai identitas sesi tepercaya');

  const tanpaSesi = await buatDispatcherIPCNativeV1({
    ...dasar, bacaSesiTepercaya: async () => null,
  }).tangani(permintaan);
  cek(!tanpaSesi.berhasil && tanpaSesi.galat?.kode === 'SESI_TIDAK_VALID', 'Sesi hilang ditolak');
  cek(jumlahEksekusi === 1, 'Sesi hilang tidak mencapai eksekutor');

  const sesiRusak = await buatDispatcherIPCNativeV1({
    ...dasar, bacaSesiTepercaya: async () => ({ idSesi: 'x', subjek: 'admin' }),
  }).tangani(permintaan);
  cek(!sesiRusak.berhasil && sesiRusak.galat?.kode === 'SESI_TIDAK_VALID', 'Format sesi tidak valid ditolak');

  const ditolak = await buatDispatcherIPCNativeV1({
    ...dasar, izinkan: async () => false,
  }).tangani(permintaan);
  cek(!ditolak.berhasil && ditolak.galat?.kode === 'TIDAK_DIOTORISASI', 'Izin ditolak fail-closed');
  cek(audit[audit.length - 1]?.status === 'ditolak', 'Penolakan dicatat dalam audit');

  const auditGagal = await buatDispatcherIPCNativeV1({
    ...dasar, tulisAudit: async () => { throw new Error('storage unavailable'); },
  }).tangani(permintaan);
  cek(!auditGagal.berhasil && auditGagal.galat?.kode === 'GAGAL', 'Audit awal gagal menghentikan operasi');
  cek(jumlahEksekusi === 1, 'Audit gagal tidak mencapai eksekutor');

  const pesanRusak = await buatDispatcherIPCNativeV1(dasar).tangani({ ...permintaan, metode: 'jalankanShell' });
  cek(!pesanRusak.berhasil && pesanRusak.galat?.kode === 'PERMINTAAN_TIDAK_VALID', 'Metode di luar allowlist ditolak');

  const timeout = await buatDispatcherIPCNativeV1({
    ...dasar,
    batasWaktuMs: 100,
    eksekusi: async (_p, konteks) => new Promise((_resolve, reject) => {
      konteks.signal.addEventListener('abort', () => reject(new Error('aborted')), { once: true });
    }),
  }).tangani(permintaan);
  cek(!timeout.berhasil && timeout.galat?.kode === 'WAKTU_HABIS', 'Operasi melewati batas waktu ditolak');
  cek(audit[audit.length - 1]?.status === 'waktu_habis', 'Timeout dicatat dalam audit');

  const bacaSesiError = await buatDispatcherIPCNativeV1({
    ...dasar, bacaSesiTepercaya: async () => { throw new Error('auth unavailable'); },
  }).tangani(permintaan);
  cek(!bacaSesiError.berhasil, 'Kegagalan autentikasi tidak membuka akses');

  console.log(`Fase 515: ${jumlah} pemeriksaan dispatcher IPC native v1 selesai.`);
}
void main();
