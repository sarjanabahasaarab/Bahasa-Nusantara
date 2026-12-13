/**
 * Fase 350 — enkripsi arsip audit NAS.
 * Kunci 256-bit wajib disediakan keychain/secret-store oleh executable host.
 * Modul ini tidak pernah menyimpan atau mencetak kunci.
 */
import { createCipheriv, createDecipheriv, randomBytes } from 'node:crypto';

export interface AmplopArsipAuditNAS {
  format: 'nusantara-nas-audit-encrypted';
  versi: 1;
  algoritma: 'AES-256-GCM';
  idKunci: string;
  iv: string;
  tag: string;
  data: string;
}
export interface KunciArsipAuditNAS { id: string; kunci: Uint8Array; }

const AAD = Buffer.from('NUSANTARA-NAS-AUDIT-ARCHIVE:v1', 'utf8');
const ID_VALID = /^[a-zA-Z0-9._-]{1,80}$/;
const BATAS_PLAIN = 8 * 1024 * 1024 + 16_384;

function kunciValid(k: KunciArsipAuditNAS): Buffer {
  if (!k || typeof k.id !== 'string' || !ID_VALID.test(k.id) ||
      !(k.kunci instanceof Uint8Array) || k.kunci.byteLength !== 32) {
    throw new Error('Key provider harus memberikan ID dan kunci AES-256 32-byte yang valid.');
  }
  return Buffer.from(k.kunci);
}
export function adalahArsipAuditTerenkripsi(teks: string): boolean {
  try {
    const v = JSON.parse(teks) as Record<string, unknown>;
    return v?.format === 'nusantara-nas-audit-encrypted';
  } catch { return false; }
}
export function enkripsiArsipAuditNAS(plain: string, sumberKunci: KunciArsipAuditNAS): string {
  if (Buffer.byteLength(plain, 'utf8') > BATAS_PLAIN) throw new Error('Arsip audit melampaui batas enkripsi.');
  const key = kunciValid(sumberKunci);
  const iv = randomBytes(12);
  const cipher = createCipheriv('aes-256-gcm', key, iv);
  cipher.setAAD(AAD);
  const data = Buffer.concat([cipher.update(plain, 'utf8'), cipher.final()]);
  const envelope: AmplopArsipAuditNAS = {
    format: 'nusantara-nas-audit-encrypted', versi: 1, algoritma: 'AES-256-GCM',
    idKunci: sumberKunci.id, iv: iv.toString('base64'), tag: cipher.getAuthTag().toString('base64'),
    data: data.toString('base64'),
  };
  key.fill(0);
  return JSON.stringify(envelope);
}
export function dekripsiArsipAuditNAS(teks: string, sumberKunci: KunciArsipAuditNAS): string {
  if (Buffer.byteLength(teks, 'utf8') > BATAS_PLAIN + 4096) throw new Error('Amplop arsip audit melampaui batas.');
  const v = JSON.parse(teks) as Partial<AmplopArsipAuditNAS>;
  if (v.format !== 'nusantara-nas-audit-encrypted' || v.versi !== 1 || v.algoritma !== 'AES-256-GCM' ||
      v.idKunci !== sumberKunci.id || typeof v.iv !== 'string' || typeof v.tag !== 'string' || typeof v.data !== 'string') {
    throw new Error('Format amplop, versi, atau identitas kunci arsip tidak cocok.');
  }
  const iv = Buffer.from(v.iv, 'base64'), tag = Buffer.from(v.tag, 'base64'), data = Buffer.from(v.data, 'base64');
  if (iv.length !== 12 || tag.length !== 16 || data.length > BATAS_PLAIN ||
      iv.toString('base64') !== v.iv || tag.toString('base64') !== v.tag || data.toString('base64') !== v.data) {
    throw new Error('Komponen amplop enkripsi tidak valid.');
  }
  const key = kunciValid(sumberKunci);
  try {
    const decipher = createDecipheriv('aes-256-gcm', key, iv);
    decipher.setAAD(AAD); decipher.setAuthTag(tag);
    const plain = Buffer.concat([decipher.update(data), decipher.final()]);
    if (plain.length > BATAS_PLAIN) throw new Error('Arsip audit terdekripsi melampaui batas.');
    return plain.toString('utf8');
  } finally { key.fill(0); }
}
