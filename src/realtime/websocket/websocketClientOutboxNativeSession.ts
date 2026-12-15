/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 491 — ruang sesi outbox native yang ditentukan oleh host.
 *
 * Kontrak ini sengaja tidak mengirim identitas pengguna pada operasi simpan,
 * daftar, atau hapus. Host native wajib mengambil principal autentikasi dari
 * sumber tepercaya miliknya dan mengikat setiap operasi SQLite secara atomik.
 */
import type {
  PesanTertundaWebSocket,
  PenyimpananPesanTertundaWebSocket,
} from './websocketClientOutbox';

export type DataOutboxNativeSesi = Omit<PesanTertundaWebSocket, 'identitasPengguna'>;

export interface KonteksSesiOutboxNative {
  identitasPengguna: string;
  idSesi: string;
  generasi: number;
}

/**
 * Implementasi Android/Desktop harus memperoleh konteks dari autentikasi host.
 * Jangan pernah mengisi konteks ini dari argumen JavaScript/renderer.
 */
export interface JembatanOutboxNativeTerikatSesi {
  konteksSesiAktif(): Promise<KonteksSesiOutboxNative | null>;
  simpanDalamSesiAktif(pesan: DataOutboxNativeSesi): Promise<{ berhasil: boolean }>;
  daftarDalamSesiAktif(): Promise<DataOutboxNativeSesi[]>;
  hapusDalamSesiAktif(idPesan: string): Promise<{ dihapus: boolean }>;
}

function validasiKonteks(k: KonteksSesiOutboxNative | null): asserts k is KonteksSesiOutboxNative {
  if (!k || typeof k.identitasPengguna !== 'string' || !k.identitasPengguna.trim() ||
      typeof k.idSesi !== 'string' || !k.idSesi.trim() ||
      !Number.isSafeInteger(k.generasi) || k.generasi < 0) {
    throw new Error('Host tidak memiliki sesi autentikasi native yang valid.');
  }
}

function validasiData(p: DataOutboxNativeSesi): void {
  if (!p || typeof p !== 'object' ||
      typeof p.idPesan !== 'string' || !p.idPesan.trim() ||
      typeof p.acara !== 'string' || !p.acara.trim() ||
      typeof p.ruang !== 'string' || !p.ruang.trim() ||
      !Number.isSafeInteger(p.dibuatPada) || p.dibuatPada < 0 ||
      !Number.isSafeInteger(p.percobaan) || p.percobaan < 0) {
    throw new TypeError('Data pesan outbox native tidak valid.');
  }
  const payload = JSON.stringify(p.data);
  if (payload === undefined || new TextEncoder().encode(payload).byteLength > 1024 * 1024) {
    throw new TypeError('Payload outbox native tidak valid atau melebihi 1 MiB.');
  }
}

function tanpaIdentitas(p: PesanTertundaWebSocket): DataOutboxNativeSesi {
  const { identitasPengguna: _identitasPengguna, ...data } = p;
  return { ...data };
}

/**
 * Adapter sisi aplikasi. Pemeriksaan konteks di sini membantu UX dan isolasi,
 * tetapi BUKAN batas keamanan: setiap metode native tetap wajib mengikat
 * principal aktif sendiri, termasuk saat terjadi pergantian akun bersamaan.
 */
export class PenyimpananOutboxNativeTerikatSesi implements PenyimpananPesanTertundaWebSocket {
  constructor(private readonly host: JembatanOutboxNativeTerikatSesi) {
    if (!host || typeof host.konteksSesiAktif !== 'function' ||
        typeof host.simpanDalamSesiAktif !== 'function' ||
        typeof host.daftarDalamSesiAktif !== 'function' ||
        typeof host.hapusDalamSesiAktif !== 'function') {
      throw new TypeError('Host native wajib menyediakan API outbox terikat sesi lengkap.');
    }
  }

  public async simpan(pesan: PesanTertundaWebSocket): Promise<void> {
    if (!pesan || typeof pesan !== 'object') throw new TypeError('Pesan outbox tidak valid.');
    validasiData(tanpaIdentitas(pesan));
    const konteks = await this.host.konteksSesiAktif();
    validasiKonteks(konteks);
    if (konteks.identitasPengguna !== pesan.identitasPengguna) {
      throw new Error('Identitas pesan tidak cocok dengan sesi host aktif.');
    }
    const hasil = await this.host.simpanDalamSesiAktif(tanpaIdentitas(pesan));
    if (!hasil || hasil.berhasil !== true) throw new Error('Host native menolak penyimpanan outbox.');
  }

  public async daftar(identitasPengguna: string): Promise<PesanTertundaWebSocket[]> {
    const konteks = await this.host.konteksSesiAktif();
    validasiKonteks(konteks);
    if (konteks.identitasPengguna !== identitasPengguna) {
      throw new Error('Identitas daftar tidak cocok dengan sesi host aktif.');
    }
    const hasil = await this.host.daftarDalamSesiAktif();
    if (!Array.isArray(hasil)) throw new Error('Host native mengembalikan daftar outbox tidak valid.');
    return hasil.map(p => {
      validasiData(p);
      return { ...p, identitasPengguna: konteks.identitasPengguna };
    });
  }

  public async hapus(identitasPengguna: string, idPesan: string): Promise<boolean> {
    const konteks = await this.host.konteksSesiAktif();
    validasiKonteks(konteks);
    if (konteks.identitasPengguna !== identitasPengguna) {
      throw new Error('Identitas hapus tidak cocok dengan sesi host aktif.');
    }
    if (typeof idPesan !== 'string' || !idPesan.trim() ||
        idPesan !== idPesan.trim() || /[\x00-\x1f\x7f]/.test(idPesan)) return false;
    const hasil = await this.host.hapusDalamSesiAktif(idPesan);
    return hasil?.dihapus === true;
  }
}
