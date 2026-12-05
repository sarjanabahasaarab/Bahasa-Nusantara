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
    if (metadata.format !== 'NUSANTARA-NAS-SIGNATURE' || metadata.versi !== 1 || metadata.algoritma !== 'Ed25519') {
      throw new Error('Format tanda tangan NAS tidak didukung.');
    }
    if (!metadata.idPenerbit || metadata.idPenerbit.length > 160) throw new Error('Identitas penerbit tidak valid.');
    if (sha256(metadata.kunciPublikPEM) !== metadata.sidikJariKunci) throw new Error('Sidik jari kunci publik tidak cocok.');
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
