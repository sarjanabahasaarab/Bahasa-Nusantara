/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 452 — adaptor autentikasi dan CSRF untuk API perangkat.
 */
import type { PermintaanWeb } from './jenis';
import type { IdentitasSesiTerverifikasiWebSocket } from '../realtime/websocket/websocketDeviceSessionManager';
import { ProteksiCSRF } from '../autentikasi/csrf';

export interface OpsiPemeriksaSesiPerangkat {
  /** Resolver wajib memakai sesi server yang telah diverifikasi; jangan membaca identitas dari input klien. */
  ambilSesiTerverifikasi: (req: PermintaanWeb) => Promise<IdentitasSesiTerverifikasiWebSocket | null>;
  asalDiizinkan: string[];
  namaKukiCSRF?: string;
  namaTajukCSRF?: string;
  verifikatorCSRF?: ProteksiCSRF;
}

/**
 * Membuat callback yang dapat langsung diberikan ke daftarkanRuteKeamananPerangkat.
 * Mutasi hanya diteruskan jika Origin cocok persis dan token header cocok dengan cookie CSRF.
 * GET tetap membutuhkan sesi sah, tetapi tidak membutuhkan token CSRF.
 */
export function buatPemeriksaSesiPerangkat(opsi: OpsiPemeriksaSesiPerangkat) {
  if (!opsi || typeof opsi.ambilSesiTerverifikasi !== 'function') {
    throw new TypeError('Resolver sesi tepercaya wajib disediakan.');
  }
  if (!Array.isArray(opsi.asalDiizinkan) || opsi.asalDiizinkan.length === 0) {
    throw new TypeError('Daftar asal aplikasi yang diizinkan wajib diisi.');
  }
  const asal = new Set(opsi.asalDiizinkan.map(value => {
    const parsed = new URL(value);
    if (parsed.origin !== value || !['https:', 'http:'].includes(parsed.protocol)) {
      throw new TypeError('Asal aplikasi harus berupa origin kanonis tanpa jalur.');
    }
    return parsed.origin;
  }));
  const namaKuki = opsi.namaKukiCSRF ?? 'nusantara_csrf';
  const namaTajuk = (opsi.namaTajukCSRF ?? 'x-csrf-token').toLowerCase();
  const csrf = opsi.verifikatorCSRF ?? new ProteksiCSRF();

  return async (req: PermintaanWeb): Promise<IdentitasSesiTerverifikasiWebSocket | null> => {
    let sesi: IdentitasSesiTerverifikasiWebSocket | null;
    try {
      sesi = await opsi.ambilSesiTerverifikasi(req);
    } catch {
      return null;
    }
    if (!sesi || typeof sesi.idPengguna !== 'string' || !sesi.idPengguna ||
        typeof sesi.idSesi !== 'string' || !sesi.idSesi) return null;

    const metode = req.metode.toUpperCase();
    if (['GET', 'HEAD', 'OPTIONS'].includes(metode)) return sesi;
    const origin = req.ambilTajuk('origin');
    if (!origin || !asal.has(origin)) return null;

    const tokenKuki = req.ambilKuki(namaKuki);
    const tokenTajuk = req.ambilTajuk(namaTajuk);
    if (!tokenKuki || !tokenTajuk || !csrf.verifikasiToken(tokenKuki, tokenTajuk)) return null;
    return sesi;
  };
}
