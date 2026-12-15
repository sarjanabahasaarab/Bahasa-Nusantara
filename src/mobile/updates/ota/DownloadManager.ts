/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA Programming Language - Phase 42
 * Pengelola Unduhan Aman (Secure Download Manager)
 */
import { ItemResourceOTA, KemajuanUnduhan } from '../types';
import { UpdateSecurityPolicy } from '../security/UpdateSecurityPolicy';

export interface OpsiUnduhan {
  timeoutMs?: number;
  maksCobaUlang?: number;
  padaKemajuan?: (kemajuan: KemajuanUnduhan) => void;
  tokenPembatalan?: { dibatalkan: boolean };
}

export class SecureDownloadManager {
  private static readonly TIMEOUT_DEFAULT = 30000;
  private static readonly RETRY_DEFAULT = 3;
  private static readonly RETRY_MAX = 10;

  public async unduhDaftarResource(
    daftarResource: ItemResourceOTA[],
    opsi: OpsiUnduhan = {}
  ): Promise<{
    sukses: boolean;
    hasilUnduhan: Map<string, string | Uint8Array>;
    totalBytes: number;
    pesan: string;
    dibatalkan: boolean;
  }> {
    const timeout = opsi.timeoutMs ?? SecureDownloadManager.TIMEOUT_DEFAULT;
    const maksCoba = opsi.maksCobaUlang ?? SecureDownloadManager.RETRY_DEFAULT;
    if (!Number.isSafeInteger(timeout) || timeout < 100 || timeout > 10 * 60 * 1000) {
      throw new Error('Timeout unduhan harus bilangan bulat 100 ms hingga 10 menit.');
    }
    if (!Number.isSafeInteger(maksCoba) || maksCoba < 1 || maksCoba > SecureDownloadManager.RETRY_MAX) {
      throw new Error(`Jumlah percobaan ulang harus bilangan bulat 1 hingga ${SecureDownloadManager.RETRY_MAX}.`);
    }
    if (!Array.isArray(daftarResource) || daftarResource.length === 0 ||
        daftarResource.length > UpdateSecurityPolicy.MAKS_JUMLAH_BERKAS) {
      throw new Error('Daftar resource OTA harus berisi 1 hingga 500 berkas.');
    }

    const hasil = new Map<string, string | Uint8Array>();
    let totalDideklarasikan = 0;
    for (const res of daftarResource) {
      if (!res || typeof res.ukuranByte !== 'number' || !Number.isSafeInteger(res.ukuranByte) || res.ukuranByte <= 0) {
        throw new Error('Ukuran setiap resource OTA harus bilangan bulat positif yang aman.');
      }
      const cekBatas = UpdateSecurityPolicy.validasiBatasUkuran(res.ukuranByte, totalDideklarasikan, hasil.size);
      if (!cekBatas.valid) throw new Error(`Pelanggaran batas ukuran pada '${res.id}': ${cekBatas.pesan}`);
      totalDideklarasikan += res.ukuranByte;
      if (!res.url || !UpdateSecurityPolicy.validasiURL(res.url).valid) {
        throw new Error(`URL resource '${res.id}' tidak aman atau tidak tersedia.`);
      }
    }

    let bytesTerunduh = 0;
    for (let i = 0; i < daftarResource.length; i++) {
      const res = daftarResource[i];
      if (opsi.tokenPembatalan?.dibatalkan) {
        return { sukses: false, hasilUnduhan: hasil, totalBytes: bytesTerunduh,
          pesan: 'Proses unduhan dibatalkan oleh pengguna.', dibatalkan: true };
      }
      const konten = await this.unduhSatuResource(res, timeout, maksCoba);
      const byteAktual = konten.byteLength;
      if (byteAktual !== res.ukuranByte) {
        throw new Error(`Ukuran resource '${res.id}' tidak cocok: diterima ${byteAktual}, diharapkan ${res.ukuranByte} byte.`);
      }
      hasil.set(res.jalurRelatif, konten);
      bytesTerunduh += byteAktual;
      opsi.padaKemajuan?.({
        bytesTerunduh, totalBytes: totalDideklarasikan,
        persentase: Math.min(100, Math.round((bytesTerunduh / totalDideklarasikan) * 100)),
        resourceSaatIni: res.id, dibatalkan: false,
      });
    }
    return { sukses: true, hasilUnduhan: hasil, totalBytes: bytesTerunduh,
      pesan: `Berhasil mengunduh ${daftarResource.length} resource OTA (${(bytesTerunduh / 1024).toFixed(1)} KB).`,
      dibatalkan: false };
  }

  private async unduhSatuResource(
    resource: ItemResourceOTA, timeoutMs: number, maksCoba: number
  ): Promise<Uint8Array> {
    let percobaan = 0;
    let galatTerakhir: unknown;
    while (percobaan < maksCoba) {
      percobaan++;
      const controller = new AbortController();
      const timer = setTimeout(() => controller.abort(), timeoutMs);
      try {
        const resp = await fetch(resource.url!, { signal: controller.signal, redirect: 'error' });
        if (!resp.ok) throw new Error(`HTTP ${resp.status} ${resp.statusText}`);
        const panjangHeader = resp.headers.get('content-length');
        if (panjangHeader !== null) {
          const panjang = Number(panjangHeader);
          if (!Number.isSafeInteger(panjang) || panjang < 0 ||
              panjang > UpdateSecurityPolicy.MAKS_UKURAN_BERKAS_TUNGGAL ||
              panjang !== resource.ukuranByte) {
            throw new Error('Content-Length resource tidak valid atau tidak cocok dengan manifest.');
          }
        }
        const buf = await resp.arrayBuffer();
        if (buf.byteLength > UpdateSecurityPolicy.MAKS_UKURAN_BERKAS_TUNGGAL) {
          throw new Error(`Ukuran unduhan (${buf.byteLength} byte) melebihi batas maksimum OTA.`);
        }
        if (buf.byteLength !== resource.ukuranByte) {
          throw new Error(`Ukuran unduhan (${buf.byteLength} byte) tidak cocok dengan manifest (${resource.ukuranByte} byte).`);
        }
        return new Uint8Array(buf);
      } catch (err) {
        galatTerakhir = err;
      } finally {
        clearTimeout(timer);
      }
    }
    const detail = galatTerakhir instanceof Error ? galatTerakhir.message : 'Network timeout';
    throw new Error(`Gagal mengunduh resource '${resource.id}' setelah ${maksCoba} percobaan: ${detail}`);
  }
}
export { SecureDownloadManager as DownloadManager };
