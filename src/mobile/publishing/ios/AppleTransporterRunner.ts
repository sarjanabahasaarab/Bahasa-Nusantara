/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Pelaksana unggah IPA melalui Apple Transporter pada macOS.
 * Tidak menggunakan shell dan tidak pernah menganggap proses yang gagal sebagai sukses.
 */
import * as fs from 'fs';
import * as path from 'path';
import * as os from 'os';
import * as crypto from 'crypto';
import { spawn } from 'child_process';

export interface OpsiAppleTransporter {
  jalurIpa: string;
  keyId: string;
  issuerId: string;
  privateKeyPath?: string;
  ukuranBytesDiharapkan: number;
  sha256Diharapkan: string;
  batasWaktuMs?: number;
}

export interface HasilAppleTransporter {
  sukses: boolean;
  ukuranBytes: number;
  sha256: string;
  pesan: string;
}

function validasiIpa(jalur: string): { realPath: string; ukuranBytes: number; sha256: string } {
  if (!jalur || jalur.includes('\0')) throw new Error('Jalur IPA tidak valid.');
  const absolute = path.resolve(jalur);
  const statLink = fs.lstatSync(absolute);
  if (statLink.isSymbolicLink() || !statLink.isFile()) throw new Error('Berkas IPA harus berupa berkas reguler, bukan symlink atau direktori.');
  const realPath = fs.realpathSync(absolute);
  const statReal = fs.statSync(realPath);
  if (!statReal.isFile() || path.extname(realPath).toLowerCase() !== '.ipa') {
    throw new Error('Apple Transporter hanya menerima berkas .ipa reguler pada alur ini.');
  }
  const digest = crypto.createHash('sha256');
  const fd = fs.openSync(realPath, 'r');
  try {
    const buffer = Buffer.alloc(1024 * 1024);
    let bytesRead = 0;
    while ((bytesRead = fs.readSync(fd, buffer, 0, buffer.length, null)) > 0) digest.update(buffer.subarray(0, bytesRead));
  } finally {
    fs.closeSync(fd);
  }
  return { realPath, ukuranBytes: statReal.size, sha256: digest.digest('hex') };
}

export async function jalankanAppleTransporter(opsi: OpsiAppleTransporter): Promise<HasilAppleTransporter> {
  if (process.platform !== 'darwin') throw new Error('Upload IPA langsung hanya didukung pada macOS dengan Xcode/Transporter terpasang.');
  if (!/^[A-Z0-9]{8,20}$/.test(opsi.keyId) || !/^[0-9a-fA-F-]{20,64}$/.test(opsi.issuerId)) {
    throw new Error('Format Key ID atau Issuer ID App Store Connect tidak valid.');
  }
  const batasWaktuMs = opsi.batasWaktuMs ?? 15 * 60 * 1000;
  if (!Number.isSafeInteger(batasWaktuMs) || batasWaktuMs < 1000 || batasWaktuMs > 60 * 60 * 1000) {
    throw new Error('Batas waktu Transporter harus 1 detik hingga 60 menit.');
  }

  const ipa = validasiIpa(opsi.jalurIpa);
  if (ipa.ukuranBytes !== opsi.ukuranBytesDiharapkan) throw new Error('Ukuran IPA berubah atau tidak cocok dengan manifest build.');
  if (!/^[a-fA-F0-9]{64}$/.test(opsi.sha256Diharapkan) || ipa.sha256.toLowerCase() !== opsi.sha256Diharapkan.toLowerCase()) {
    throw new Error('SHA-256 IPA tidak cocok dengan manifest build.');
  }

  const keyDir = process.env.APP_STORE_CONNECT_PRIVATE_KEYS_DIR ||
    path.join(os.homedir(), '.appstoreconnect', 'private_keys');
  const keyPath = opsi.privateKeyPath ? path.resolve(opsi.privateKeyPath) : path.join(keyDir, `AuthKey_${opsi.keyId}.p8`);
  const keyStat = fs.lstatSync(keyPath);
  if (keyStat.isSymbolicLink() || !keyStat.isFile()) throw new Error('Berkas private key App Store Connect harus berupa berkas reguler yang aman.');
  const keyReal = fs.realpathSync(keyPath);
  if (!fs.statSync(keyReal).isFile()) throw new Error('Berkas private key App Store Connect tidak valid.');

  const args = ['iTMSTransporter', '-m', 'upload', '-assetFile', ipa.realPath, '-apiKey', opsi.keyId, '-apiIssuer', opsi.issuerId];
  return await new Promise<HasilAppleTransporter>((resolve, reject) => {
    const child = spawn('xcrun', args, { shell: false, windowsHide: true, stdio: ['ignore', 'pipe', 'pipe'] });
    let stdout = '';
    let stderr = '';
    let settled = false;
    const finish = (error?: Error, result?: HasilAppleTransporter) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      if (error) reject(error);
      else resolve(result!);
    };
    const timer = setTimeout(() => {
      child.kill('SIGTERM');
      const force = setTimeout(() => child.kill('SIGKILL'), 5000);
      force.unref?.();
      finish(new Error('Apple Transporter melewati batas waktu; proses dihentikan dan status upload tidak diklaim berhasil.'));
    }, batasWaktuMs);
    child.stdout?.on('data', (chunk: Buffer) => { stdout = (stdout + chunk.toString()).slice(-20000); });
    child.stderr?.on('data', (chunk: Buffer) => { stderr = (stderr + chunk.toString()).slice(-20000); });
    child.once('error', (err: Error) => finish(new Error(`Gagal menjalankan xcrun/Transporter: ${err.message}`)));
    child.once('close', (code: number | null, signal: string | null) => {
      if (code === 0) {
        finish(undefined, {
          sukses: true,
          ukuranBytes: ipa.ukuranBytes,
          sha256: ipa.sha256,
          pesan: 'Apple Transporter selesai dengan kode 0. Periksa App Store Connect untuk status pemrosesan build; kode 0 bukan persetujuan TestFlight.',
        });
      } else {
        const detail = (stderr || stdout).trim().slice(-4000);
        finish(new Error(`Transporter keluar dengan kode ${String(code)} (sinyal ${String(signal)}). ${detail}`));
      }
    });
  });
}
