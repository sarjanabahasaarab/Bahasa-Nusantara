/**
 * Fase 343 — jurnal audit persisten untuk operasi paket NAS.
 *
 * Adapter filesystem harus berasal dari proses host tepercaya. Lokasi berkas
 * ditetapkan konfigurasi host, bukan dari renderer. ACL OS tetap tanggung jawab
 * executable host; mode POSIX di sini hanya lapisan perlindungan tambahan.
 */
import { createHash } from 'node:crypto';

export interface FSJurnalAuditNAS {
  mkdir(jalur: string, opsi: { recursive: true; mode: number }): Promise<unknown>;
  readFile(jalur: string, encoding: 'utf8'): Promise<string>;
  appendFile(jalur: string, isi: string, opsi: { encoding: 'utf8'; mode: number }): Promise<void>;
}

export interface EntriAuditNAS {
  tindakan: 'pratinjau' | 'pasang' | 'hapus';
  idAplikasi?: string;
  berhasil: boolean;
  alasan: string;
  waktu: string;
}

interface RekamanAuditNAS extends EntriAuditNAS {
  versi: 1;
  sebelumnya: string;
  hash: string;
}

export interface OpsiPencatatAuditNAS {
  fs: FSJurnalAuditNAS;
  /** Jalur tetap yang dipilih executable host; jangan menerima nilai dari renderer. */
  jalurBerkas: string;
  batasByte?: number;
}

const HASH_AWAL = '0'.repeat(64);
const BATAS_DEFAULT = 4 * 1024 * 1024;
const ID_VALID = /^[a-z0-9][a-z0-9._-]{0,119}$/i;

function validasiJalur(jalur: string): void {
  if (typeof jalur !== 'string' || jalur.length < 2 || jalur.length > 1024 ||
      jalur.includes('\0') || /(^|[\\/])\.\.([\\/]|$)/.test(jalur) ||
      !(/^(?:\/|[A-Za-z]:[\\/])/.test(jalur))) {
    throw new Error('Lokasi jurnal audit host tidak valid.');
  }
}

function aman(teks: string): string {
  return teks
    .replace(/(?:Bearer|token|secret|password)\s*[:= ]\s*[^\s,;]+/gi, '[RAHASIA-DISENSOR]')
    .replace(/(?:[A-Za-z]:\\|\/)(?:[^\s,;]+[\\/])*[^\s,;]*/g, '[JALUR-DISENSOR]')
    .replace(/\b[A-Za-z0-9_-]{32,}\b/g, '[TOKEN-DISENSOR]')
    .replace(/[\r\n\t]+/g, ' ')
    .slice(0, 240);
}

function payload(entri: EntriAuditNAS, sebelumnya: string) {
  return {
    versi: 1 as const,
    tindakan: entri.tindakan,
    ...(entri.idAplikasi && ID_VALID.test(entri.idAplikasi) ? { idAplikasi: entri.idAplikasi } : {}),
    berhasil: entri.berhasil,
    alasan: aman(entri.alasan),
    waktu: new Date(entri.waktu).toISOString(),
    sebelumnya,
  };
}

function hashPayload(nilai: ReturnType<typeof payload>): string {
  return createHash('sha256').update(JSON.stringify(nilai), 'utf8').digest('hex');
}

function parseDanVerifikasi(isi: string): RekamanAuditNAS[] {
  if (!isi) return [];
  const baris = isi.split('\n').filter(Boolean);
  const hasil: RekamanAuditNAS[] = [];
  let sebelumnya = HASH_AWAL;
  for (const barisAudit of baris) {
    let nilai: RekamanAuditNAS;
    try { nilai = JSON.parse(barisAudit) as RekamanAuditNAS; }
    catch { throw new Error('Jurnal audit rusak: format JSON tidak valid.'); }
    const inti = payload(nilai, sebelumnya);
    if (nilai.versi !== 1 || nilai.sebelumnya !== sebelumnya ||
        nilai.hash !== hashPayload(inti) ||
        !['pratinjau', 'pasang', 'hapus'].includes(nilai.tindakan) ||
        typeof nilai.berhasil !== 'boolean') {
      throw new Error('Jurnal audit rusak atau rantai integritas tidak cocok.');
    }
    sebelumnya = nilai.hash;
    hasil.push(nilai);
  }
  return hasil;
}

export function buatPencatatAuditNAS(opsi: OpsiPencatatAuditNAS) {
  validasiJalur(opsi.jalurBerkas);
  const batasByte = opsi.batasByte ?? BATAS_DEFAULT;
  if (!Number.isSafeInteger(batasByte) || batasByte < 1024 || batasByte > 64 * 1024 * 1024) {
    throw new Error('Batas ukuran jurnal audit tidak valid.');
  }
  let antrean: Promise<void> = Promise.resolve();

  async function bacaSemua(): Promise<string> {
    try { return await opsi.fs.readFile(opsi.jalurBerkas, 'utf8'); }
    catch (error) {
      if (error && typeof error === 'object' && 'code' in error && error.code === 'ENOENT') return '';
      throw error;
    }
  }

  async function verifikasi(): Promise<{ valid: boolean; jumlah: number; ukuranByte: number }> {
    const isi = await bacaSemua();
    if (new TextEncoder().encode(isi).byteLength > batasByte) {
      throw new Error('Jurnal audit melewati batas ukuran; host harus mengarsipkan secara aman.');
    }
    const rekaman = parseDanVerifikasi(isi);
    return { valid: true, jumlah: rekaman.length, ukuranByte: new TextEncoder().encode(isi).byteLength };
  }

  async function catat(entri: EntriAuditNAS): Promise<void> {
    const operasi = antrean.then(async () => {
      if (!entri || !['pratinjau', 'pasang', 'hapus'].includes(entri.tindakan) ||
          typeof entri.berhasil !== 'boolean' || typeof entri.alasan !== 'string' ||
          typeof entri.waktu !== 'string' || !Number.isFinite(Date.parse(entri.waktu)) ||
          (entri.idAplikasi !== undefined && !ID_VALID.test(entri.idAplikasi))) {
        throw new Error('Entri audit NAS tidak valid.');
      }
      await opsi.fs.mkdir((opsi.jalurBerkas.slice(0, Math.max(opsi.jalurBerkas.lastIndexOf('/'), opsi.jalurBerkas.lastIndexOf('\\'))) || '/'), { recursive: true, mode: 0o700 });
      const isi = await bacaSemua();
      const ukuran = new TextEncoder().encode(isi).byteLength;
      if (ukuran > batasByte) throw new Error('Jurnal audit melewati batas ukuran.');
      const rekaman = parseDanVerifikasi(isi);
      const sebelumnya = rekaman.at(-1)?.hash ?? HASH_AWAL;
      const inti = payload(entri, sebelumnya);
      const lengkap: RekamanAuditNAS = { ...inti, hash: hashPayload(inti) };
      const baris = JSON.stringify(lengkap) + '\n';
      if (ukuran + new TextEncoder().encode(baris).byteLength > batasByte) {
        throw new Error('Jurnal audit mencapai batas ukuran; operasi dihentikan sampai rotasi aman dilakukan host.');
      }
      await opsi.fs.appendFile(opsi.jalurBerkas, baris, { encoding: 'utf8', mode: 0o600 });
    });
    antrean = operasi.catch(() => {});
    return operasi;
  }

  async function verifikasiIsi(isi: string): Promise<void> {
    if (new TextEncoder().encode(isi).byteLength > batasByte) throw new Error('Jurnal audit melewati batas ukuran.');
    parseDanVerifikasi(isi);
  }

  async function isiTerverifikasi(): Promise<string> {
    const isi = await bacaSemua();
    await verifikasiIsi(isi);
    return isi;
  }
  async function denganJurnalTerverifikasi<T>(operasiHost: (isi: string) => Promise<T>): Promise<T> {
    const operasi = antrean.then(async () => {
      const isi = await isiTerverifikasi();
      return operasiHost(isi);
    });
    antrean = operasi.then(() => undefined, () => undefined);
    return operasi;
  }
  async function baca(terakhir = 100): Promise<EntriAuditNAS[]> {
    if (!Number.isSafeInteger(terakhir) || terakhir < 1 || terakhir > 500) {
      throw new Error('Jumlah rekaman audit yang diminta tidak valid.');
    }
    await verifikasi();
    const rekaman = parseDanVerifikasi(await bacaSemua());
    return rekaman.slice(-terakhir).map(({ tindakan, idAplikasi, berhasil, alasan, waktu }) => ({
      tindakan, ...(idAplikasi ? { idAplikasi } : {}), berhasil, alasan, waktu,
    }));
  }

  return { catat, verifikasi, baca, verifikasiIsi, isiTerverifikasi, denganJurnalTerverifikasi };
}
