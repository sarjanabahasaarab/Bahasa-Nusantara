/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Penandatanganan penerbit Ed25519 untuk paket NUSANTARA (.NAS).
 */
import { ArchiveBuilder } from '../build/archive-builder';
import { safeCrypto, safeFS, safeOS, safePath } from '../compiler/llvm/node-compat';
import { periksaPaketNAS } from './nas';

export interface KunciPenerbitNAS {
  kunciPrivatPEM: string;
  kunciPublikPEM: string;
}

export interface PernyataanRotasiKunciNAS {
  format: 'NUSANTARA-NAS-KEY-ROTATION';
  versi: 1;
  algoritma: 'Ed25519';
  idPenerbit: string;
  sidikJariKunciLama: string;
  kunciPublikBaruPEM: string;
  sidikJariKunciBaru: string;
  tandaTangan: string;
}

export interface MetadataTandaTanganNAS {
  format: 'NUSANTARA-NAS-SIGNATURE';
  versi: 1;
  algoritma: 'Ed25519';
  idPenerbit: string;
  sidikJariKunci: string;
  kunciPublikPEM: string;
  tandaTangan: string;
  ditandatanganiPada: string;
}

function sha256(teks: string): string {
  return ArchiveBuilder.computeSha256(new TextEncoder().encode(teks));
}

function bytesTeks(teks: string): Uint8Array {
  return new TextEncoder().encode(teks);
}

export function buatKunciPenerbitNAS(): KunciPenerbitNAS {
  const pair = safeCrypto.generateEd25519KeyPair();
  return { kunciPrivatPEM: pair.privateKey, kunciPublikPEM: pair.publicKey };
}

function muatanRotasiKunciNAS(
  idPenerbit: string,
  sidikJariKunciLama: string,
  kunciPublikBaruPEM: string,
  sidikJariKunciBaru: string,
): Uint8Array {
  return bytesTeks([
    'NUSANTARA-NAS-KEY-ROTATION',
    '1',
    idPenerbit,
    sidikJariKunciLama.toLowerCase(),
    sidikJariKunciBaru.toLowerCase(),
    kunciPublikBaruPEM,
  ].join('\n'));
}

/** Membuat bukti rotasi yang wajib ditandatangani oleh kunci lama yang masih dipercaya. */
export function buatPernyataanRotasiKunciNAS(
  idPenerbit: string,
  kunciLama: KunciPenerbitNAS,
  kunciPublikBaruPEM: string,
): PernyataanRotasiKunciNAS {
  if (!idPenerbit.trim() || idPenerbit.length > 160) throw new Error('ID penerbit harus berisi 1–160 karakter.');
  if (!kunciLama.kunciPrivatPEM.includes('PRIVATE KEY') || !kunciLama.kunciPublikPEM.includes('PUBLIC KEY')) {
    throw new Error('Pasangan kunci lama Ed25519 tidak valid.');
  }
  if (!kunciPublikBaruPEM.includes('PUBLIC KEY')) throw new Error('Kunci publik baru harus berupa PEM.');
  const oldFingerprint = sha256(kunciLama.kunciPublikPEM);
  const newFingerprint = sha256(kunciPublikBaruPEM);
  if (oldFingerprint === newFingerprint) throw new Error('Kunci baru harus berbeda dari kunci lama.');
  const payload = muatanRotasiKunciNAS(idPenerbit, oldFingerprint, kunciPublikBaruPEM, newFingerprint);
  const signature = safeCrypto.signEd25519(payload, kunciLama.kunciPrivatPEM);
  if (!safeCrypto.verifyEd25519(payload, signature, kunciLama.kunciPublikPEM)) {
    throw new Error('Pasangan kunci lama tidak cocok; bukti rotasi tidak dibuat.');
  }
  return {
    format: 'NUSANTARA-NAS-KEY-ROTATION',
    versi: 1,
    algoritma: 'Ed25519',
    idPenerbit,
    sidikJariKunciLama: oldFingerprint,
    kunciPublikBaruPEM,
    sidikJariKunciBaru: newFingerprint,
    tandaTangan: signature,
  };
}

/** Memverifikasi bukti rotasi menggunakan kunci lama dari trust store. */
export function verifikasiPernyataanRotasiKunciNAS(
  pernyataan: PernyataanRotasiKunciNAS,
  kunciPublikLamaPEM: string,
): { valid: boolean; pesan: string } {
  try {
    if (pernyataan.format !== 'NUSANTARA-NAS-KEY-ROTATION' || pernyataan.versi !== 1 ||
        pernyataan.algoritma !== 'Ed25519') throw new Error('Format pernyataan rotasi tidak didukung.');
    if (!pernyataan.idPenerbit.trim() || pernyataan.idPenerbit.length > 160) throw new Error('ID penerbit tidak valid.');
    if (sha256(kunciPublikLamaPEM) !== pernyataan.sidikJariKunciLama.toLowerCase()) {
      throw new Error('Sidik jari kunci lama tidak cocok.');
    }
    if (sha256(pernyataan.kunciPublikBaruPEM) !== pernyataan.sidikJariKunciBaru.toLowerCase()) {
      throw new Error('Sidik jari kunci baru tidak cocok.');
    }
    const payload = muatanRotasiKunciNAS(
      pernyataan.idPenerbit,
      pernyataan.sidikJariKunciLama,
      pernyataan.kunciPublikBaruPEM,
      pernyataan.sidikJariKunciBaru,
    );
    const valid = safeCrypto.verifyEd25519(payload, pernyataan.tandaTangan, kunciPublikLamaPEM);
    return { valid, pesan: valid ? 'Rotasi disahkan oleh kunci lama.' : 'Tanda tangan rotasi tidak valid.' };
  } catch (error: any) {
    return { valid: false, pesan: error?.message || String(error) };
  }
}

export function tandatanganiPaketNAS(
  berkasNAS: string,
  kunci: KunciPenerbitNAS,
  idPenerbit: string,
): { sukses: boolean; pesan: string; sidikJariKunci?: string } {
  const temp = safeFS.mkdtempSync(safePath.join(safeOS.tmpdir(), 'nas-sign-'));
  try {
    if (!idPenerbit.trim() || idPenerbit.length > 160) throw new Error('ID penerbit harus berisi 1–160 karakter.');
    const valid = periksaPaketNAS(berkasNAS);
    if (!valid.sukses || !valid.manifest) throw new Error(valid.pesan);
    const archive = safeFS.readFileBufferSync(safePath.resolve(berkasNAS));
    const extracted = ArchiveBuilder.extractZip(archive, temp, { maxEntries: 5001, maxTotalBytes: 257 * 1024 * 1024 });
    if (extracted.some(p => safePath.basename(p) === 'signature.nas.json')) throw new Error('Paket sudah memiliki tanda tangan; buat ulang dari sumber sebelum menandatangani ulang.');
    const manifestText = safeFS.readFileSync(safePath.join(temp, 'manifest.nas.json'));
    const fingerprint = sha256(kunci.kunciPublikPEM);
    const metadata: MetadataTandaTanganNAS = {
      format: 'NUSANTARA-NAS-SIGNATURE',
      versi: 1,
      algoritma: 'Ed25519',
      idPenerbit,
      sidikJariKunci: fingerprint,
      kunciPublikPEM: kunci.kunciPublikPEM,
      tandaTangan: safeCrypto.signEd25519(bytesTeks(manifestText), kunci.kunciPrivatPEM),
      ditandatanganiPada: new Date().toISOString(),
    };
    safeFS.writeFileSync(safePath.join(temp, 'signature.nas.json'), JSON.stringify(metadata, null, 2));
    const entries: Array<{ name: string; content: Uint8Array; mode: number }> = [];
    const collect = (directory: string, prefix = '') => {
      for (const name of safeFS.readdirSync(directory).sort()) {
        const full = safePath.join(directory, name);
        const relative = prefix ? `${prefix}/${name}` : name;
        const stat = safeFS.lstatSync(full);
        if (!stat || stat.isSymbolicLink()) throw new Error(`Jalur paket tidak aman: ${relative}`);
        if (stat.isDirectory()) collect(full, relative);
        else if (stat.isFile()) entries.push({ name: relative, content: safeFS.readFileBufferSync(full), mode: stat.mode & 0o777 });
        else throw new Error(`Jenis berkas tidak didukung: ${relative}`);
      }
    };
    collect(temp);
    safeFS.writeFileSync(safePath.resolve(berkasNAS), ArchiveBuilder.createZip(entries));
    return { sukses: true, sidikJariKunci: fingerprint, pesan: `Paket NAS berhasil ditandatangani oleh penerbit ${idPenerbit} (Ed25519).` };
  } catch (error: any) {
    return { sukses: false, pesan: error?.message || String(error) };
  } finally {
    safeFS.rmSync(temp, { recursive: true, force: true });
  }
}

export function verifikasiTandaTanganNAS(
  metadata: MetadataTandaTanganNAS,
  manifestText: string,
  kunciPublikTepercayaPEM?: string,
): { valid: boolean; tepercaya: boolean; pesan: string } {
  try {
    if (!metadata || typeof metadata !== 'object' ||
        metadata.format !== 'NUSANTARA-NAS-SIGNATURE' || metadata.versi !== 1 || metadata.algoritma !== 'Ed25519') {
      throw new Error('Format tanda tangan NAS tidak didukung.');
    }
    if (typeof metadata.idPenerbit !== 'string' || !metadata.idPenerbit.trim() || metadata.idPenerbit.length > 160) {
      throw new Error('Identitas penerbit tidak valid.');
    }
    if (typeof metadata.kunciPublikPEM !== 'string' || !metadata.kunciPublikPEM.includes('PUBLIC KEY') ||
        typeof metadata.tandaTangan !== 'string' || !metadata.tandaTangan.trim() ||
        typeof metadata.sidikJariKunci !== 'string' || !/^[a-f0-9]{64}$/i.test(metadata.sidikJariKunci)) {
      throw new Error('Metadata kunci atau tanda tangan NAS tidak valid.');
    }
    if (typeof metadata.ditandatanganiPada !== 'string') {
      throw new Error('Waktu penandatanganan NAS tidak valid.');
    }
    const waktuTandaTangan = Date.parse(metadata.ditandatanganiPada);
    if (!Number.isFinite(waktuTandaTangan) || new Date(waktuTandaTangan).toISOString() !== metadata.ditandatanganiPada) {
      throw new Error('Waktu penandatanganan NAS harus berupa timestamp ISO 8601 UTC yang valid.');
    }
    if (sha256(metadata.kunciPublikPEM) !== metadata.sidikJariKunci.toLowerCase()) {
      throw new Error('Sidik jari kunci publik tidak cocok.');
    }
    if (kunciPublikTepercayaPEM && kunciPublikTepercayaPEM !== metadata.kunciPublikPEM) {
      return { valid: false, tepercaya: false, pesan: 'Kunci penerbit tidak cocok dengan daftar kunci tepercaya.' };
    }
    const valid = safeCrypto.verifyEd25519(bytesTeks(manifestText), metadata.tandaTangan, metadata.kunciPublikPEM);
    return {
      valid,
      tepercaya: valid && Boolean(kunciPublikTepercayaPEM),
      pesan: valid
        ? (kunciPublikTepercayaPEM ? 'Tanda tangan valid dan kunci penerbit tepercaya.' : 'Tanda tangan valid secara kriptografis; penerbit belum dipastikan tepercaya.')
        : 'Tanda tangan Ed25519 tidak valid.',
    };
  } catch (error: any) {
    return { valid: false, tepercaya: false, pesan: error?.message || String(error) };
  }
}
