/**
 * Fase 346 — rotasi, pemulihan ekor, dan verifikasi arsip jurnal audit NAS.
 *
 * Operasi filesystem atomik disediakan executable host tepercaya. Arsip selalu
 * ditulis dan diverifikasi sebelum jurnal aktif dikosongkan (urutan crash-safe).
 */
import { createHash } from 'node:crypto';

const BATAS_ARSIP_DEFAULT = 8 * 1024 * 1024;
const BATAS_ENTRI_DEFAULT = 50_000;

export interface ArsipJurnalAuditNAS {
  format: 'nusantara-nas-audit-archive';
  versi: 1;
  dibuatPada: string;
  jumlahEntri: number;
  ukuranByte: number;
  sha256: string;
  isi: string;
}

export interface OpsiRotasiJurnalAuditNAS {
  isiJurnal: string;
  verifikasiJurnal: (isi: string) => void | Promise<void>;
  /** Harus membuat arsip baru secara eksklusif dan atomik; jika sudah ada, kembalikan isinya. */
  simpanArsipAtomik: (namaArsip: string, isiArsip: string) => Promise<string>;
  /** Hanya dipanggil setelah arsip yang tersimpan dibaca ulang dan diverifikasi. */
  kosongkanJurnalAtomik: () => Promise<void>;
  sekarang?: () => Date;
  batasByte?: number;
  batasEntri?: number;
}

function sha256(teks: string): string {
  return createHash('sha256').update(teks, 'utf8').digest('hex');
}

function hitungByte(teks: string): number {
  return new TextEncoder().encode(teks).byteLength;
}

function validasiBatas(batasByte: number, batasEntri: number): void {
  if (!Number.isSafeInteger(batasByte) || batasByte < 1024 || batasByte > 64 * 1024 * 1024 ||
      !Number.isSafeInteger(batasEntri) || batasEntri < 1 || batasEntri > 1_000_000) {
    throw new Error('Batas arsip audit NAS tidak valid.');
  }
}

function hitungEntri(isi: string): number {
  if (!isi) return 0;
  if (!isi.endsWith('\\n')) throw new Error('Jurnal belum lengkap: baris terakhir tidak utuh.');
  return isi.split('\\n').length - 1;
}

export function buatArsipJurnalAuditNAS(
  isiJurnal: string,
  dibuatPada = new Date(),
  batasByte = BATAS_ARSIP_DEFAULT,
  batasEntri = BATAS_ENTRI_DEFAULT,
): ArsipJurnalAuditNAS {
  validasiBatas(batasByte, batasEntri);
  if (!(dibuatPada instanceof Date) || !Number.isFinite(dibuatPada.getTime())) {
    throw new Error('Waktu pembuatan arsip tidak valid.');
  }
  const ukuranByte = hitungByte(isiJurnal);
  const jumlahEntri = hitungEntri(isiJurnal);
  if (ukuranByte > batasByte || jumlahEntri > batasEntri) {
    throw new Error('Jurnal melampaui batas ukuran atau jumlah entri arsip.');
  }
  return {
    format: 'nusantara-nas-audit-archive',
    versi: 1,
    dibuatPada: dibuatPada.toISOString(),
    jumlahEntri,
    ukuranByte,
    sha256: sha256(isiJurnal),
    isi: isiJurnal,
  };
}

export function verifikasiArsipJurnalAuditNAS(
  isiArsip: string,
  batasByte = BATAS_ARSIP_DEFAULT,
  batasEntri = BATAS_ENTRI_DEFAULT,
  verifikasiJurnal?: (isi: string) => void | Promise<void>,
): ArsipJurnalAuditNAS {
  validasiBatas(batasByte, batasEntri);
  if (hitungByte(isiArsip) > batasByte + 16_384) throw new Error('Berkas arsip melampaui batas ukuran.');
  let arsip: ArsipJurnalAuditNAS;
  try { arsip = JSON.parse(isiArsip) as ArsipJurnalAuditNAS; }
  catch { throw new Error('Format arsip audit tidak valid.'); }
  if (!arsip || arsip.format !== 'nusantara-nas-audit-archive' || arsip.versi !== 1 ||
      typeof arsip.isi !== 'string' || typeof arsip.sha256 !== 'string' ||
      !/^[a-f0-9]{64}$/.test(arsip.sha256) ||
      !Number.isSafeInteger(arsip.jumlahEntri) || !Number.isSafeInteger(arsip.ukuranByte) ||
      typeof arsip.dibuatPada !== 'string' || !Number.isFinite(Date.parse(arsip.dibuatPada))) {
    throw new Error('Metadata arsip audit tidak valid.');
  }
  if (hitungByte(arsip.isi) !== arsip.ukuranByte || arsip.ukuranByte > batasByte ||
      hitungEntri(arsip.isi) !== arsip.jumlahEntri || arsip.jumlahEntri > batasEntri ||
      sha256(arsip.isi) !== arsip.sha256) {
    throw new Error('Integritas atau batas arsip audit tidak cocok.');
  }
  return arsip;
}

/**
 * Memulihkan hanya fragmen terakhir yang tidak diakhiri newline.
 * Kerusakan pada baris lengkap tidak pernah dibuang otomatis.
 */
export async function pulihkanEkorJurnalAuditNAS(
  isiJurnal: string,
  verifikasiJurnal: (isi: string) => void | Promise<void>,
): Promise<{ isiPulih: string; fragmenDibuang: boolean }> {
  if (!isiJurnal) return { isiPulih: '', fragmenDibuang: false };
  if (isiJurnal.endsWith('\\n')) {
    await verifikasiJurnal(isiJurnal);
    return { isiPulih: isiJurnal, fragmenDibuang: false };
  }
  const batas = isiJurnal.lastIndexOf('\\n') + 1;
  const utuh = isiJurnal.slice(0, batas);
  await verifikasiJurnal(utuh);
  return { isiPulih: utuh, fragmenDibuang: true };
}

export async function rotasiJurnalAuditNAS(opsi: OpsiRotasiJurnalAuditNAS): Promise<{
  diputar: boolean;
  namaArsip?: string;
  jumlahEntri: number;
  sha256?: string;
}> {
  const batasByte = opsi.batasByte ?? BATAS_ARSIP_DEFAULT;
  const batasEntri = opsi.batasEntri ?? BATAS_ENTRI_DEFAULT;
  validasiBatas(batasByte, batasEntri);
  const isi = opsi.isiJurnal;
  if (!isi) return { diputar: false, jumlahEntri: 0 };
  await opsi.verifikasiJurnal(isi);
  const arsip = buatArsipJurnalAuditNAS(
    isi, (opsi.sekarang ?? (() => new Date()))(), batasByte, batasEntri,
  );
  const namaArsip = `audit-${arsip.sha256.slice(0, 24)}.nas-archive.json`;
  const serial = JSON.stringify(arsip);
  const tersimpan = await opsi.simpanArsipAtomik(namaArsip, serial);
  const terverifikasi = verifikasiArsipJurnalAuditNAS(
    tersimpan, batasByte, batasEntri, opsi.verifikasiJurnal,
  );
  if (terverifikasi.sha256 !== arsip.sha256) {
    throw new Error('Arsip tersimpan berbeda dari jurnal sumber; jurnal aktif dipertahankan.');
  }
  await opsi.kosongkanJurnalAtomik();
  return { diputar: true, namaArsip, jumlahEntri: arsip.jumlahEntri, sha256: arsip.sha256 };
}
