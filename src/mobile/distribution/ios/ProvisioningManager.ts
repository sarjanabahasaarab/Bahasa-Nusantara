/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * NUSANTARA Phase 40 — verifikasi Apple provisioning profile.
 *
 * Profil hanya dinyatakan valid setelah CMS diverifikasi oleh utilitas Apple
 * pada macOS. File non-kosong atau ekstensi .mobileprovision saja bukan bukti.
 */
import * as fs from 'fs';
import { execFileSync } from 'child_process';

export interface InfoProvisioningProfile {
  nama: string;
  uuid: string;
  appId: string;
  timId: string;
  tanggalKadaluarsa: string;
  apakahKadaluarsa: boolean;
  entitlements: Record<string, unknown>;
}

export class ProvisioningManager {
  public static periksaProfil(jalurBerkas?: string): {
    ada: boolean;
    valid: boolean;
    info?: InfoProvisioningProfile;
    pesan: string;
  } {
    if (!jalurBerkas?.trim()) {
      return { ada: false, valid: false, pesan: 'Jalur file .mobileprovision tidak ditentukan.' };
    }
    let stats: fs.Stats;
    try {
      stats = fs.statSync(jalurBerkas);
      if (!stats.isFile() || stats.size < 1 || stats.size > 10 * 1024 * 1024) {
        return { ada: false, valid: false, pesan: 'Provisioning profile harus berupa file reguler berukuran 1 byte–10 MB.' };
      }
    } catch {
      return { ada: false, valid: false, pesan: 'Provisioning profile tidak ditemukan atau tidak dapat dibaca.' };
    }
    if (process.platform !== 'darwin') {
      return { ada: true, valid: false, pesan: 'Verifikasi tanda tangan CMS provisioning profile memerlukan macOS dan utilitas security cms.' };
    }
    try {
      const plist = execFileSync('/usr/bin/security', ['cms', '-D', '-i', jalurBerkas], {
        encoding: 'utf8', stdio: ['ignore', 'pipe', 'pipe'], timeout: 15000,
      });
      const scalar = (key: string): string | undefined => {
        const match = plist.match(new RegExp('<key>' + key + '<\\/key>\\s*<(?:string|date)>([\\s\\S]*?)<\\/(?:string|date)>'));
        return match?.[1]?.trim();
      };
      const uuid = scalar('UUID');
      const nama = scalar('Name');
      const expiration = scalar('ExpirationDate');
      const appId = scalar('application-identifier');
      const teamBlock = plist.match(/<key>TeamIdentifier<\/key>\s*<array>\s*<string>([^<]+)<\/string>/);
      const timId = teamBlock?.[1]?.trim();
      if (!uuid || !nama || !expiration || !appId || !timId) {
        return { ada: true, valid: false, pesan: 'CMS terbaca tetapi field wajib provisioning profile tidak lengkap.' };
      }
      const expiresAt = new Date(expiration);
      if (!Number.isFinite(expiresAt.getTime())) {
        return { ada: true, valid: false, pesan: 'Tanggal kedaluwarsa provisioning profile tidak valid.' };
      }
      const apakahKadaluarsa = expiresAt.getTime() <= Date.now();
      const entitlements: Record<string, unknown> = {};
      const entitlementsBlock = plist.match(/<key>Entitlements<\/key>\s*<dict>([\s\S]*?)<\/dict>/);
      if (entitlementsBlock) {
        for (const match of entitlementsBlock[1].matchAll(/<key>([^<]+)<\/key>\s*<(string|true|false)>([^<]*)/g)) {
          entitlements[match[1]] = match[2] === 'true' ? true : match[2] === 'false' ? false : match[3];
        }
      }
      if (apakahKadaluarsa) {
        return { ada: true, valid: false, pesan: 'Provisioning profile telah kedaluwarsa.' };
      }
      return {
        ada: true, valid: true,
        info: { nama, uuid, appId, timId, tanggalKadaluarsa: expiresAt.toISOString(), apakahKadaluarsa, entitlements },
        pesan: 'Tanda tangan CMS diverifikasi oleh security cms dan profil belum kedaluwarsa.',
      };
    } catch {
      return { ada: true, valid: false, pesan: 'Verifikasi CMS gagal; profil palsu, rusak, atau tidak didukung ditolak.' };
    }
  }
}
