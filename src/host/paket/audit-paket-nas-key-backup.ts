/**
 * Fase 361 — cadangan dan pemulihan kunci arsip audit NAS.
 *
 * Cadangan hanya berisi kunci yang dienkripsi dengan kata sandi pemulihan
 * menggunakan scrypt + AES-256-GCM. Pemulihan menyimpan kunci secara create-only
 * dan TIDAK mengaktifkannya otomatis.
 */
import { createCipheriv, createDecipheriv, randomBytes, scryptSync, timingSafeEqual } from 'node:crypto';
import type { PenyimpananSiklusKunciNAS } from './audit-paket-nas-key-lifecycle';

const FORMAT = 'nusantara-nas-key-backup';
const VERSI = 1;
const ID_VALID = /^[a-zA-Z0-9._-]{1,80}$/;
const BATAS_BUNDLE = 16 * 1024;
const AAD_PREFIX = Buffer.from('NUSANTARA-NAS-KEY-BACKUP:v1:', 'utf8');
const PARAM = { N: 32768, r: 8, p: 1, maxmem: 64 * 1024 * 1024 };

export class PemulihanKunciDibatalkanError extends Error {
  constructor() { super('Pemulihan dibatalkan sebelum kunci disimpan.'); this.name = 'PemulihanKunciDibatalkanError'; }
}

interface AmplopCadanganKunciNAS {
  format: typeof FORMAT;
  versi: 1;
  algoritma: 'AES-256-GCM';
  derivasi: 'scrypt';
  idKunci: string;
  salt: string;
  iv: string;
  tag: string;
  data: string;
}

function validasiMasukan(id: string, kataSandi: string): void {
  if (typeof id !== 'string' || !ID_VALID.test(id)) throw new Error('ID kunci cadangan tidak valid.');
  if (typeof kataSandi !== 'string' || kataSandi.length < 12 || Buffer.byteLength(kataSandi, 'utf8') > 1024) {
    throw new Error('Kata sandi pemulihan harus terdiri dari minimal 12 karakter dan maksimal 1024 byte.');
  }
}
function decodeBase64(teks: unknown, panjang?: number): Buffer {
  if (typeof teks !== 'string' || !/^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$/.test(teks)) {
    throw new Error('Komponen cadangan tidak valid.');
  }
  const hasil = Buffer.from(teks, 'base64');
  if (hasil.toString('base64') !== teks || (panjang !== undefined && hasil.length !== panjang)) {
    throw new Error('Ukuran komponen cadangan tidak valid.');
  }
  return hasil;
}
function derive(kataSandi: string, salt: Buffer): Buffer {
  return scryptSync(Buffer.from(kataSandi, 'utf8'), salt, 32, PARAM);
}

/** Membuat berkas cadangan terenkripsi; material kunci tidak pernah dikembalikan dalam bentuk terbuka. */
export async function buatCadanganKunciArsipNAS(
  penyimpanan: PenyimpananSiklusKunciNAS,
  id: string,
  kataSandi: string,
): Promise<string> {
  validasiMasukan(id, kataSandi);
  const sumber = await penyimpanan.ambilKunci(id);
  if (!sumber || sumber.id !== id || !(sumber.kunci instanceof Uint8Array) || sumber.kunci.byteLength !== 32) {
    sumber?.kunci?.fill(0);
    throw new Error('Kunci tidak ditemukan atau material kunci tidak valid.');
  }
  const salt = randomBytes(16);
  const iv = randomBytes(12);
  const key = derive(kataSandi, salt);
  try {
    const cipher = createCipheriv('aes-256-gcm', key, iv);
    cipher.setAAD(Buffer.concat([AAD_PREFIX, Buffer.from(id, 'utf8')]));
    const data = Buffer.concat([cipher.update(sumber.kunci), cipher.final()]);
    const envelope: AmplopCadanganKunciNAS = {
      format: FORMAT, versi: VERSI, algoritma: 'AES-256-GCM', derivasi: 'scrypt',
      idKunci: id, salt: salt.toString('base64'), iv: iv.toString('base64'),
      tag: cipher.getAuthTag().toString('base64'), data: data.toString('base64'),
    };
    const hasil = JSON.stringify(envelope);
    if (Buffer.byteLength(hasil, 'utf8') > BATAS_BUNDLE) throw new Error('Cadangan kunci melampaui batas ukuran.');
    return hasil;
  } finally {
    key.fill(0);
    sumber.kunci.fill(0);
  }
}

/**
 * Memulihkan kunci sebagai kunci nonaktif. Pemanggil harus meminta konfirmasi
 * terpisah sebelum mengaktifkannya; ID yang sudah ada tidak pernah ditimpa.
 */
export async function pulihkanCadanganKunciArsipNAS(
  penyimpanan: PenyimpananSiklusKunciNAS,
  bundle: string,
  kataSandi: string,
  konfirmasiSebelumSimpan?: (id: string) => Promise<boolean>,
): Promise<{ berhasil: true; id: string; aktif: false }> {
  if (typeof bundle !== 'string' || Buffer.byteLength(bundle, 'utf8') > BATAS_BUNDLE) {
    throw new Error('Berkas cadangan kosong atau melampaui batas ukuran.');
  }
  if (typeof kataSandi !== 'string' || kataSandi.length < 12 || Buffer.byteLength(kataSandi, 'utf8') > 1024) {
    throw new Error('Kata sandi pemulihan tidak memenuhi ketentuan.');
  }
  const v = JSON.parse(bundle) as Partial<AmplopCadanganKunciNAS>;
  if (v.format !== FORMAT || v.versi !== VERSI || v.algoritma !== 'AES-256-GCM' ||
      v.derivasi !== 'scrypt' || typeof v.idKunci !== 'string' || !ID_VALID.test(v.idKunci)) {
    throw new Error('Format atau identitas cadangan kunci tidak didukung.');
  }
  const salt = decodeBase64(v.salt, 16);
  const iv = decodeBase64(v.iv, 12);
  const tag = decodeBase64(v.tag, 16);
  const data = decodeBase64(v.data, 32);
  const key = derive(kataSandi, salt);
  let material: Buffer | null = null;
  try {
    const decipher = createDecipheriv('aes-256-gcm', key, iv);
    decipher.setAAD(Buffer.concat([AAD_PREFIX, Buffer.from(v.idKunci, 'utf8')]));
    decipher.setAuthTag(tag);
    material = Buffer.concat([decipher.update(data), decipher.final()]);
    if (material.length !== 32) throw new Error('Material kunci hasil pemulihan tidak valid.');
    // Konfirmasi tepercaya dilakukan setelah autentikasi AEAD berhasil, tetapi sebelum ada perubahan penyimpanan.
    if (konfirmasiSebelumSimpan && !await konfirmasiSebelumSimpan(v.idKunci)) throw new PemulihanKunciDibatalkanError();
    await penyimpanan.simpanKunciBaru(v.idKunci, material);
    const verifikasi = await penyimpanan.ambilKunci(v.idKunci);
    try {
      if (!verifikasi || verifikasi.id !== v.idKunci || !(verifikasi.kunci instanceof Uint8Array) ||
          verifikasi.kunci.byteLength !== 32 ||
          !timingSafeEqual(Buffer.from(verifikasi.kunci), material)) {
        throw new Error('Verifikasi kunci hasil pemulihan gagal.');
      }
    } finally { verifikasi?.kunci?.fill(0); }
    return { berhasil: true, id: v.idKunci, aktif: false };
  } finally {
    key.fill(0);
    material?.fill(0);
  }
}
