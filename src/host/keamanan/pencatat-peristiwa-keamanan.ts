/**
 * Fase 429 — kontrak pencatatan peristiwa keamanan lintas layanan.
 *
 * Modul ini hanya memvalidasi dan menyerahkan peristiwa ke penyimpanan milik
 * host. Modul tidak membuat sumber aktivitas, tidak menyediakan penyimpanan
 * palsu, dan tidak menyatakan bahwa suatu domain sudah terintegrasi.
 */
export type DomainPeristiwaKeamanan =
  | 'paket_nas'
  | 'jaringan_dns'
  | 'firewall'
  | 'driver'
  | 'layanan_sistem';

export type HasilPeristiwaKeamanan = 'berhasil' | 'gagal' | 'ditolak';

export interface MasukanPeristiwaKeamanan {
  domain: DomainPeristiwaKeamanan;
  sumber: string;
  aksi: string;
  hasil: HasilPeristiwaKeamanan;
  waktu: string;
  ringkasan: string;
}

export interface PeristiwaKeamananTervalidasi extends MasukanPeristiwaKeamanan {
  versi: 1;
}

export interface PenyimpanPeristiwaKeamanan {
  /** Implementasi harus berasal dari proses host tepercaya, bukan renderer. */
  tulis(peristiwa: PeristiwaKeamananTervalidasi): Promise<void>;
}

const DOMAIN = new Set<DomainPeristiwaKeamanan>([
  'paket_nas', 'jaringan_dns', 'firewall', 'driver', 'layanan_sistem',
]);
const HASIL = new Set<HasilPeristiwaKeamanan>(['berhasil', 'gagal', 'ditolak']);
const IDENTITAS_VALID = /^[a-z][a-z0-9._-]{0,63}$/;
const WAKTU_DENGAN_ZONA = /^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}(?:\.\d{1,3})?(?:Z|[+-]\d{2}:\d{2})$/;

function waktuValid(waktu: string): boolean {
  const bagian = /^(\\d{4})-(\\d{2})-(\\d{2})T(\\d{2}):(\\d{2}):(\\d{2})(?:\\.\\d{1,3})?(Z|[+-](\\d{2}):(\\d{2}))$/.exec(waktu);
  if (!bagian) return false;
  const tahun = Number(bagian[1]);
  const bulan = Number(bagian[2]);
  const hari = Number(bagian[3]);
  const jam = Number(bagian[4]);
  const menit = Number(bagian[5]);
  const detik = Number(bagian[6]);
  const kabisat = tahun % 4 === 0 && (tahun % 100 !== 0 || tahun % 400 === 0);
  const hariPerBulan = [31, kabisat ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31];
  if (tahun < 1 || bulan < 1 || bulan > 12 || hari < 1 || hari > hariPerBulan[bulan - 1] ||
      jam > 23 || menit > 59 || detik > 59) return false;
  if (bagian[8] !== undefined &&
      (Number(bagian[8]) > 23 || Number(bagian[9]) > 59)) return false;
  return Number.isFinite(Date.parse(waktu));
}

function ringkasanAman(teks: string): string {
  return teks
    .replace(/(?:bearer\s+|(?:token|secret|password|kata sandi)\s*[:=]\s*)[^\s,;]+/gi, '[RAHASIA-DISENSOR]')
    .replace(/(?:[A-Za-z]:\\(?:[^\\\s]+\\)*[^\\\s]*|\/(?:[A-Za-z0-9._-]+\/)*[A-Za-z0-9._-]+)/g, '[JALUR-DISENSOR]')
    .replace(/[\r\n\t\u0000-\u001f\u007f]+/g, ' ')
    .trim()
    .slice(0, 200);
}

export function validasiPeristiwaKeamanan(
  masukan: MasukanPeristiwaKeamanan,
): PeristiwaKeamananTervalidasi {
  if (!masukan || typeof masukan !== 'object' ||
      !DOMAIN.has(masukan.domain) ||
      typeof masukan.sumber !== 'string' || !IDENTITAS_VALID.test(masukan.sumber) ||
      typeof masukan.aksi !== 'string' || !IDENTITAS_VALID.test(masukan.aksi) ||
      !HASIL.has(masukan.hasil) ||
      typeof masukan.waktu !== 'string' || !WAKTU_DENGAN_ZONA.test(masukan.waktu) ||
      !waktuValid(masukan.waktu) ||
      typeof masukan.ringkasan !== 'string' || masukan.ringkasan.trim().length === 0) {
    throw new Error('Peristiwa keamanan tidak memenuhi kontrak Fase 429.');
  }
  return {
    versi: 1,
    domain: masukan.domain,
    sumber: masukan.sumber,
    aksi: masukan.aksi,
    hasil: masukan.hasil,
    waktu: new Date(masukan.waktu).toISOString(),
    ringkasan: ringkasanAman(masukan.ringkasan),
  };
}

export function buatPencatatPeristiwaKeamanan(penyimpan: PenyimpanPeristiwaKeamanan) {
  if (!penyimpan || typeof penyimpan.tulis !== 'function') {
    throw new Error('Penyimpan peristiwa keamanan dari host tidak tersedia.');
  }
  let antrean: Promise<void> = Promise.resolve();

  async function catat(masukan: MasukanPeristiwaKeamanan): Promise<PeristiwaKeamananTervalidasi> {
    const peristiwa = validasiPeristiwaKeamanan(masukan);
    const operasi = antrean.then(() => penyimpan.tulis(peristiwa));
    antrean = operasi.catch(() => undefined);
    await operasi;
    return peristiwa;
  }

  return { catat };
}
