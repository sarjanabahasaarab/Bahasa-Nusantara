/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 450 — API pusat keamanan perangkat.
 */
import type { RouterWeb } from './router';
import type { MiddlewareWeb, PermintaanWeb } from './jenis';
import type { IdentitasSesiTerverifikasiWebSocket, PengelolaPerangkatSesiWebSocket } from '../realtime/websocket/websocketDeviceSessionManager';

export interface OpsiRuteKeamananPerangkat {
  pengelola: PengelolaPerangkatSesiWebSocket;
  /** Wajib memverifikasi autentikasi dari sumber tepercaya dan CSRF untuk POST/DELETE. */
  identifikasiSesi: (req: PermintaanWeb) => Promise<IdentitasSesiTerverifikasiWebSocket | null>;
  awalan?: string;
}

function identitasValid(value: unknown): value is IdentitasSesiTerverifikasiWebSocket {
  if (!value || typeof value !== 'object') return false;
  const sesi = value as Record<string, unknown>;
  const valid = (v: unknown) => typeof v === 'string' && v.length > 0 && v.length <= 128 && /^[a-zA-Z0-9._-]+$/.test(v);
  return valid(sesi.idPengguna) && valid(sesi.idSesi);
}

/** Mendaftarkan endpoint pengelolaan perangkat pada RouterWeb yang sudah ada. */
export function daftarkanRuteKeamananPerangkat(router: RouterWeb, opsi: OpsiRuteKeamananPerangkat): void {
  if (!router || !opsi?.pengelola || typeof opsi.identifikasiSesi !== 'function') {
    throw new TypeError('Router, pengelola perangkat, dan pemeriksa sesi wajib tersedia.');
  }
  const awalan = (opsi.awalan ?? '/api/akun/keamanan/perangkat').replace(/\/+$/, '');
  if (!awalan.startsWith('/') || awalan.includes('..')) throw new TypeError('Awalan rute keamanan perangkat tidak valid.');
  const sesiPerPermintaan = new WeakMap<object, IdentitasSesiTerverifikasiWebSocket>();
  const wajibMasuk: MiddlewareWeb = async (req, res, lanjut) => {
    try {
      const sesi = await opsi.identifikasiSesi(req);
      if (!identitasValid(sesi)) {
        res.status(401).json({ sukses: false, galat: 'AUTENTIKASI_DIBUTUHKAN', pesan: 'Masuk diperlukan untuk mengelola perangkat.' }, 401);
        return;
      }
      sesiPerPermintaan.set(req as object, sesi);
      await lanjut();
    } catch {
      res.status(401).json({ sukses: false, galat: 'SESI_TIDAK_VALID', pesan: 'Sesi tidak dapat diverifikasi.' }, 401);
    }
  };
  const sesi = (req: PermintaanWeb) => {
    const value = sesiPerPermintaan.get(req as object);
    if (!value) throw new Error('Konteks sesi terverifikasi tidak tersedia.');
    return value;
  };

  router.get(awalan, async (req, res) => {
    try {
      const identitas = sesi(req);
      const daftar = await opsi.pengelola.daftarPerangkat(identitas);
      // ID sesi dan ID pengguna internal tidak pernah dikirim ke klien.
      res.json({ sukses: true, perangkat: daftar.map(p => ({
        idPerangkat: p.idPerangkat,
        namaPerangkat: p.namaPerangkat,
        platform: p.platform,
        versiAplikasi: p.versiAplikasi ?? null,
        dibuatPada: p.dibuatPada,
        terakhirAktifPada: p.terakhirAktifPada,
        kedaluwarsaPada: p.kedaluwarsaPada,
        perangkatSaatIni: p.idSesi === identitas.idSesi,
      })) });
    } catch {
      res.status(503).json({ sukses: false, galat: 'DAFTAR_PERANGKAT_GAGAL', pesan: 'Daftar perangkat sementara tidak tersedia.' }, 503);
    }
  }, wajibMasuk);

  router.delete(awalan + '/:idPerangkat', async (req, res) => {
    try {
      const hasil = await opsi.pengelola.cabutPerangkat(sesi(req), req.ambilParam('idPerangkat') ?? '');
      if (hasil.gagal > 0) {
        res.status(503).json({ sukses: false, galat: 'PENCABUTAN_SEBAGIAN_GAGAL', ...hasil }, 503);
        return;
      }
      res.json({ sukses: true, ...hasil });
    } catch {
      res.status(503).json({ sukses: false, galat: 'PENCABUTAN_GAGAL', pesan: 'Perangkat tidak berhasil dicabut.' }, 503);
    }
  }, wajibMasuk);

  router.post(awalan + '/cabut-lainnya', async (req, res) => {
    try {
      const hasil = await opsi.pengelola.cabutSemuaPerangkat(sesi(req), true);
      if (hasil.gagal > 0) {
        res.status(503).json({ sukses: false, galat: 'PENCABUTAN_SEBAGIAN_GAGAL', ...hasil }, 503);
        return;
      }
      res.json({ sukses: true, ...hasil, sesiSaatIniDipertahankan: true });
    } catch {
      res.status(503).json({ sukses: false, galat: 'PENCABUTAN_GAGAL', pesan: 'Perangkat lain tidak berhasil dicabut.' }, 503);
    }
  }, wajibMasuk);
}
