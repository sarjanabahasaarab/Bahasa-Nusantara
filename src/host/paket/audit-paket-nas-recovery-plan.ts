/** Fase 368 — rencana pemulihan arsip yang terikat pada hash isi. */
import { createHash, timingSafeEqual } from 'node:crypto';

export interface RencanaPemulihanArsipNAS {
  nama: string;
  sha256: string;
  ukuranByte: number;
  dibuatPada: string;
}
const NAMA_VALID = /^audit-[a-f0-9]{24}\.nas-archive\.json$/;
const HASH_VALID = /^[a-f0-9]{64}$/;

export function buatRencanaPemulihanArsipNAS(nama: string, isiTersimpan: string, dibuatPada = new Date().toISOString()): RencanaPemulihanArsipNAS {
  if (!NAMA_VALID.test(nama)) throw new Error('Nama arsip tidak valid untuk rencana pemulihan.');
  const ukuranByte = Buffer.byteLength(isiTersimpan, 'utf8');
  if (ukuranByte < 1 || ukuranByte > 8 * 1024 * 1024 + 20_480) throw new Error('Ukuran arsip di luar batas pemulihan.');
  const waktu = new Date(dibuatPada);
  if (!Number.isFinite(waktu.getTime())) throw new Error('Waktu pembuatan rencana tidak valid.');
  return { nama, sha256: createHash('sha256').update(isiTersimpan, 'utf8').digest('hex'), ukuranByte, dibuatPada: waktu.toISOString() };
}

export function cocokkanArsipDenganRencanaNAS(rencana: Pick<RencanaPemulihanArsipNAS, 'nama' | 'sha256' | 'ukuranByte'>, isiTerkini: string): boolean {
  if (!rencana || !NAMA_VALID.test(rencana.nama) || !HASH_VALID.test(rencana.sha256) ||
      !Number.isSafeInteger(rencana.ukuranByte) || rencana.ukuranByte < 1 ||
      rencana.ukuranByte > 8 * 1024 * 1024 + 20_480) return false;
  const hash = createHash('sha256').update(isiTerkini, 'utf8').digest();
  const diharapkan = Buffer.from(rencana.sha256, 'hex');
  return Buffer.byteLength(isiTerkini, 'utf8') === rencana.ukuranByte &&
    diharapkan.length === hash.length && timingSafeEqual(hash, diharapkan);
}
