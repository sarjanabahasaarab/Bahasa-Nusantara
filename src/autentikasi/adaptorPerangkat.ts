/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 453 — penghubung sesi autentikasi pusat dengan manajemen perangkat.
 */
import type { PermintaanWeb } from '../web/jenis';
import type { IdentitasSesiTerverifikasiWebSocket } from '../realtime/websocket/websocketDeviceSessionManager';
import type { LayananAutentikasi } from './layanan';

/**
 * Mengikat daftar/pencabutan perangkat langsung ke PengelolaSesi autentikasi.
 * Token mentah hanya dibaca dari mekanisme validasi request yang sudah ada;
 * pencabutan lintas perangkat memakai ID sesi internal, bukan token klien.
 */
export function buatAdaptorSesiAutentikasiPerangkat(autentikasi: LayananAutentikasi) {
  if (!autentikasi || typeof autentikasi.validasiPermintaan !== 'function' ||
      !autentikasi.pengelolaSesi ||
      typeof autentikasi.pengelolaSesi.hapusSesiBerdasarkanId !== 'function') {
    throw new TypeError('Layanan autentikasi dan pengelola sesi pusat wajib tersedia.');
  }

  return {
    ambilSesiTerverifikasi: async (req: PermintaanWeb): Promise<IdentitasSesiTerverifikasiWebSocket | null> => {
      const hasil = autentikasi.validasiPermintaan(req);
      if (!hasil || !Number.isSafeInteger(hasil.pengguna.id) || hasil.pengguna.id <= 0 ||
          !hasil.sesi?.id || !hasil.tokenSesi) return null;
      return { idPengguna: String(hasil.pengguna.id), idSesi: hasil.sesi.id };
    },
    cabutSesi: async (idSesi: string): Promise<void> => {
      if (!/^[a-f0-9]{32}$/i.test(idSesi)) throw new TypeError('ID sesi autentikasi tidak valid.');
      const dicabut = autentikasi.pengelolaSesi.hapusSesiBerdasarkanId(idSesi);
      if (!dicabut) throw new Error('Sesi tidak ditemukan atau sudah dicabut.');
    },
  };
}
