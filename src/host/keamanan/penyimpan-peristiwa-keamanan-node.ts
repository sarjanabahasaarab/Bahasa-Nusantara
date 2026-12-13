/**
 * Fase 430 — penyimpan persisten peristiwa keamanan pada host POSIX.
 * Memakai adapter filesystem audit NAS: kepemilikan, mode privat, tanpa symlink,
 * O_NOFOLLOW, dan fsync. Satu proses host menjadi satu penulis; hash-chain
 * mendeteksi korupsi, bukan pemalsuan oleh administrator yang mengganti jurnal.
 */
import { createHash } from 'node:crypto';
import { dirname } from 'node:path';
import {
  validasiPeristiwaKeamanan,
  type PeristiwaKeamananTervalidasi,
  type PenyimpanPeristiwaKeamanan,
} from './pencatat-peristiwa-keamanan';
import { buatPenyimpananAuditNASNode } from '../paket/audit-paket-nas-node';

interface RekamanTersimpan {
  versi: 1;
  peristiwa: PeristiwaKeamananTervalidasi;
  sebelumnya: string;
  hash: string;
}
const HASH_AWAL = '0'.repeat(64);
const BATAS_BYTE = 4 * 1024 * 1024;

function hashRekaman(inti: Omit<RekamanTersimpan, 'hash'>): string {
  return createHash('sha256').update(JSON.stringify(inti), 'utf8').digest('hex');
}
function validasiRekamanMentah(nilai: unknown, sebelumnya: string): RekamanTersimpan {
  if (!nilai || typeof nilai !== 'object') throw new Error('Jurnal peristiwa keamanan rusak: rekaman bukan objek.');
  const rekaman = nilai as RekamanTersimpan;
  const peristiwa = validasiPeristiwaKeamanan(rekaman.peristiwa);
  if (rekaman.versi !== 1 || rekaman.sebelumnya !== sebelumnya ||
      JSON.stringify(peristiwa) !== JSON.stringify(rekaman.peristiwa)) {
    throw new Error('Jurnal peristiwa keamanan rusak: skema atau urutan hash tidak cocok.');
  }
  const inti = { versi: 1 as const, peristiwa, sebelumnya };
  const hash = hashRekaman(inti);
  if (typeof rekaman.hash !== 'string' || rekaman.hash !== hash) {
    throw new Error('Jurnal peristiwa keamanan rusak: verifikasi integritas gagal.');
  }
  return { ...inti, hash };
}
function parseJurnal(isi: string): RekamanTersimpan[] {
  if (!isi) return [];
  if (!isi.endsWith('\\n')) throw new Error('Jurnal peristiwa keamanan memiliki rekaman terakhir yang terpotong.');
  const hasil: RekamanTersimpan[] = [];
  let sebelumnya = HASH_AWAL;
  const baris = isi.split('\n');
  if (baris.at(-1) === '') baris.pop();
  for (const teks of baris) {
    if (!teks) throw new Error('Jurnal peristiwa keamanan memiliki baris kosong di tengah.');
    let nilai: unknown;
    try { nilai = JSON.parse(teks); }
    catch { throw new Error('Jurnal peristiwa keamanan rusak: JSON tidak valid.'); }
    const rekaman = validasiRekamanMentah(nilai, sebelumnya);
    hasil.push(rekaman);
    sebelumnya = rekaman.hash;
  }
  return hasil;
}
export function buatPenyimpanPeristiwaKeamananNode(jalurBerkas: string) {
  const penyimpanan = buatPenyimpananAuditNASNode(jalurBerkas);
  let antrean: Promise<void> = Promise.resolve();
  async function bacaIsi(): Promise<string> {
    try { return await penyimpanan.fs.readFile(penyimpanan.jalurBerkas, 'utf8'); }
    catch (error) {
      if (error && typeof error === 'object' && 'code' in error && error.code === 'ENOENT') return '';
      throw error;
    }
  }
  async function bacaSemua(): Promise<RekamanTersimpan[]> {
    const isi = await bacaIsi();
    if (Buffer.byteLength(isi, 'utf8') > BATAS_BYTE) throw new Error('Jurnal peristiwa keamanan melewati batas 4 MiB; penulisan dihentikan.');
    return parseJurnal(isi);
  }
  async function tulis(peristiwa: PeristiwaKeamananTervalidasi): Promise<void> {
    const operasi = antrean.then(async () => {
      const tervalidasi = validasiPeristiwaKeamanan(peristiwa);
      if (JSON.stringify(tervalidasi) !== JSON.stringify(peristiwa)) throw new Error('Peristiwa keamanan tidak dalam bentuk kanonis.');
      await penyimpanan.fs.mkdir(dirname(penyimpanan.jalurBerkas), { recursive: true, mode: 0o700 });
      const isi = await bacaIsi();
      if (Buffer.byteLength(isi, 'utf8') > BATAS_BYTE) throw new Error('Jurnal peristiwa keamanan melewati batas 4 MiB; penulisan dihentikan.');
      const rekamanLama = parseJurnal(isi);
      const sebelumnya = rekamanLama.at(-1)?.hash ?? HASH_AWAL;
      const inti = { versi: 1 as const, peristiwa: tervalidasi, sebelumnya };
      const rekaman: RekamanTersimpan = { ...inti, hash: hashRekaman(inti) };
      const baris = JSON.stringify(rekaman) + '\n';
      if (Buffer.byteLength(isi, 'utf8') + Buffer.byteLength(baris, 'utf8') > BATAS_BYTE) {
        throw new Error('Jurnal peristiwa keamanan mencapai batas 4 MiB; rotasi host diperlukan.');
      }
      await penyimpanan.fs.appendFile(penyimpanan.jalurBerkas, baris, { encoding: 'utf8', mode: 0o600 });
    });
    antrean = operasi.catch(() => undefined);
    return operasi;
  }
  async function verifikasi(): Promise<{ valid: true; jumlah: number; ukuranByte: number }> {
    const isi = await bacaIsi();
    const ukuranByte = Buffer.byteLength(isi, 'utf8');
    if (ukuranByte > BATAS_BYTE) throw new Error('Jurnal peristiwa keamanan melewati batas 4 MiB.');
    const rekaman = parseJurnal(isi);
    return { valid: true, jumlah: rekaman.length, ukuranByte };
  }
  async function baca(terakhir = 100): Promise<PeristiwaKeamananTervalidasi[]> {
    if (!Number.isSafeInteger(terakhir) || terakhir < 1 || terakhir > 500) throw new Error('Jumlah peristiwa keamanan yang diminta tidak valid.');
    return (await bacaSemua()).slice(-terakhir).map(item => item.peristiwa);
  }
  const api: PenyimpanPeristiwaKeamanan = { tulis };
  return { api, tulis, baca, verifikasi, periksaKeamanan: penyimpanan.periksaKeamanan };
}
