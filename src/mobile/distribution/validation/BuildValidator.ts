/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA Programming Language - Phase 40
 * Validator Hasil Build Distribusi Mobile (Build Validator)
 */

import * as crypto from 'crypto';
import * as fs from 'fs';
import * as path from 'path';
import { ArtefakHasilDistribusi } from '../types';
import { ZipBuilder } from '../core/ZipBuilder';

export interface HasilValidasiBuildMobile {
  valid: boolean;
  adaBerkas: boolean;
  ukuranBytes: number;
  sha256Sah: boolean;
  zipSah?: boolean;
  pesan: string;
}

export class BuildValidator {
  public static verifikasiChecksumBerkas(jalurFile: string, expectedSha256: string): { cocok: boolean; aktualSha256: string } {
    const isi = fs.readFileSync(jalurFile);
    const aktualSha256 = crypto.createHash('sha256').update(isi).digest('hex');
    return {
      cocok: aktualSha256.toLowerCase() === expectedSha256.toLowerCase(),
      aktualSha256,
    };
  }

  public static buatSha256Sums(daftarArtefak: ArtefakHasilDistribusi[]): string {
    return daftarArtefak
      .filter((a) => a.sha256 && a.namaBerkas)
      .map((a) => `${a.sha256}  ${path.basename(a.namaBerkas)}`)
      .join('\n') + (daftarArtefak.length > 0 ? '\n' : '');
  }

  public static verifikasiSha256Sums(isiSums: string, direktoriArtefak: string): { valid: boolean; daftarGagal: string[] } {
    const daftarGagal: string[] = [];
    const baris = isiSums.split(/\r?\n/).map((b) => b.trim()).filter(Boolean);
    if (baris.length === 0) return { valid: false, daftarGagal: ['Berkas SHA256SUMS kosong.'] };

    let rootReal: string;
    try {
      rootReal = fs.realpathSync(path.resolve(direktoriArtefak));
      if (!fs.statSync(rootReal).isDirectory()) {
        return { valid: false, daftarGagal: ['Direktori artefak bukan direktori yang valid.'] };
      }
    } catch {
      return { valid: false, daftarGagal: ['Direktori artefak tidak ditemukan atau tidak dapat diakses.'] };
    }

    const namaSudahDiproses = new Set<string>();
    for (const item of baris) {
      const m = item.match(/^([0-9a-fA-F]{64})\s+\*?(.+)$/);
      if (!m) {
        daftarGagal.push('Baris format SHA256SUMS tidak sah: ' + item);
        continue;
      }
      const expected = m[1].toLowerCase();
      const relName = m[2].trim();
      const segmen = relName.split('/');
      if (!relName || path.posix.isAbsolute(relName) || /^[a-zA-Z]:/.test(relName) ||
          relName.includes('\\') || relName.includes('\0') ||
          segmen.some((bagian) => bagian === '..' || bagian === '.' || bagian.length === 0)) {
        daftarGagal.push('Jalur tidak aman dalam SHA256SUMS: ' + relName);
        continue;
      }

      const target = path.resolve(rootReal, ...segmen);
      if (!target.startsWith(rootReal + path.sep)) {
        daftarGagal.push('Path traversal pada SHA256SUMS: ' + relName);
        continue;
      }
      if (namaSudahDiproses.has(target)) {
        daftarGagal.push('Entri duplikat dalam SHA256SUMS: ' + relName);
        continue;
      }
      namaSudahDiproses.add(target);

      try {
        const targetReal = fs.realpathSync(target);
        if (!targetReal.startsWith(rootReal + path.sep)) {
          daftarGagal.push('Target checksum keluar dari direktori artefak: ' + relName);
          continue;
        }
        if (fs.lstatSync(target).isSymbolicLink()) {
          daftarGagal.push('Symlink tidak diizinkan dalam SHA256SUMS: ' + relName);
          continue;
        }
        if (!fs.statSync(targetReal).isFile()) {
          daftarGagal.push('Target checksum bukan berkas biasa: ' + relName);
          continue;
        }
        const cek = BuildValidator.verifikasiChecksumBerkas(targetReal, expected);
        if (!cek.cocok) {
          daftarGagal.push('Checksum tidak cocok untuk ' + relName + ': diharapkan ' +
            expected.slice(0, 12) + '..., aktual ' + cek.aktualSha256.slice(0, 12) + '...');
        }
      } catch {
        daftarGagal.push('Berkas checksum tidak ditemukan atau tidak dapat dibaca: ' + relName);
      }
    }
    return { valid: daftarGagal.length === 0, daftarGagal };
  }

  public static validasiArtefak(artefak: ArtefakHasilDistribusi): HasilValidasiBuildMobile {
    if (!artefak || !artefak.jalurLokal) {
      return {
        valid: false,
        adaBerkas: false,
        ukuranBytes: 0,
        sha256Sah: false,
        pesan: 'Informasi artefak build tidak lengkap atau jalur berkas null.',
      };
    }

    if (!fs.existsSync(artefak.jalurLokal)) {
      return {
        valid: false,
        adaBerkas: false,
        ukuranBytes: 0,
        sha256Sah: false,
        pesan: `Berkas artefak '${artefak.namaBerkas}' tidak ditemukan di lokasi: ${artefak.jalurLokal}`,
      };
    }

    try {
      const stat = fs.statSync(artefak.jalurLokal);
      const formatHex = Boolean(artefak.sha256 && /^[0-9a-fA-F]{64}$/.test(artefak.sha256));

      if (stat.isDirectory()) {
        const infoPlist = path.join(artefak.jalurLokal, 'Info.plist');
        const adaInfo = fs.existsSync(infoPlist) && fs.statSync(infoPlist).size > 0;
        const infoBytes = adaInfo ? fs.readFileSync(infoPlist) : Buffer.alloc(0);
        const hashAktual = adaInfo ? crypto.createHash('sha256').update(infoBytes).digest('hex') : '';
        const sha256Sah = formatHex && hashAktual.toLowerCase() === artefak.sha256.toLowerCase();
        const ok = adaInfo && sha256Sah;
        return {
          valid: ok,
          adaBerkas: adaInfo,
          ukuranBytes: adaInfo ? infoBytes.length : 0,
          sha256Sah,
          pesan: ok
            ? `Direktori arsip struktural '${artefak.namaBerkas}' sah (Info.plist + SHA-256 terverifikasi; bukan bukti binary native).`
            : `Direktori arsip '${artefak.namaBerkas}' tidak lengkap atau SHA-256 Info.plist tidak cocok.`,
        };
      }

      const adaBerkas = stat.size > 0;
      const isiBytes = fs.readFileSync(artefak.jalurLokal);
      const actualHash = crypto.createHash('sha256').update(isiBytes).digest('hex');
      const sha256Sah = formatHex && actualHash.toLowerCase() === artefak.sha256.toLowerCase();

      let zipSah = true;
      let zipGalat = '';
      if (artefak.format === 'apk' || artefak.format === 'aab') {
        const cekZip = ZipBuilder.validasiDanBacaArsipZip(new Uint8Array(isiBytes));
        zipSah = cekZip.valid;
        zipGalat = cekZip.galat || '';
      }

      const valid = adaBerkas && sha256Sah && zipSah;
      return {
        valid,
        adaBerkas,
        ukuranBytes: stat.size,
        sha256Sah,
        zipSah,
        pesan: valid
          ? `Artefak '${artefak.namaBerkas}' sah (${(stat.size / 1024).toFixed(1)} KB, sha256: ${artefak.sha256.substring(0, 12)}...)`
          : !sha256Sah
          ? `Integritas SHA-256 artefak '${artefak.namaBerkas}' tidak cocok (kemungkinan berkas berubah/korup).`
          : `Struktur arsip '${artefak.namaBerkas}' tidak valid: ${zipGalat}`,
      };
    } catch (err: any) {
      return {
        valid: false,
        adaBerkas: false,
        ukuranBytes: 0,
        sha256Sah: false,
        pesan: `Gagal membaca artefak: ${err.message}`,
      };
    }
  }
}
