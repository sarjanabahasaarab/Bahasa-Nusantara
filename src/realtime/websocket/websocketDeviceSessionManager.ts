/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 449 — pengelolaan perangkat dan sesi WebSocket lintas perangkat.
 *
 * Catatan perangkat hanya dibuat dari profil sesi yang telah diverifikasi server.
 * ID perangkat adalah ID aplikasi yang diberikan server, bukan fingerprint rahasia.
 */
export type PlatformPerangkatWebSocket = 'nusantara' | 'android' | 'ios' | 'windows' | 'macos' | 'linux' | 'web' | 'lainnya';

export interface PerangkatSesiWebSocket {
  idPerangkat: string;
  idSesi: string;
  idPengguna: string;
  namaPerangkat: string;
  platform: PlatformPerangkatWebSocket;
  versiAplikasi?: string;
  dibuatPada: number;
  terakhirAktifPada: number;
  kedaluwarsaPada: number;
}

export interface IdentitasSesiTerverifikasiWebSocket {
  idPengguna: string;
  idSesi: string;
}

export interface MetadataPerangkatWebSocket {
  idPerangkat: string;
  namaPerangkat: string;
  platform: PlatformPerangkatWebSocket;
  versiAplikasi?: string;
}

export interface PenyimpanPerangkatSesiWebSocket {
  simpan(perangkat: PerangkatSesiWebSocket): Promise<void>;
  daftar(idPengguna: string): Promise<PerangkatSesiWebSocket[]>;
  hapus(idPerangkat: string, idSesi: string): Promise<boolean>;
}

export interface OpsiPengelolaPerangkatSesiWebSocket {
  penyimpan: PenyimpanPerangkatSesiWebSocket;
  cabutSesi: (idSesi: string) => Promise<void>;
  putusSesi?: (idSesi: string) => number | Promise<number>;
  sekarang?: () => number;
  masaBerlakuMs?: number;
}

const token = (v: unknown, nama: string): asserts v is string => {
  if (typeof v !== 'string' || !v.trim() || v.length > 128 || !/^[a-zA-Z0-9._-]+$/.test(v)) {
    throw new TypeError(`${nama} tidak valid.`);
  }
};
const teks = (v: unknown, nama: string, maksimum: number): asserts v is string => {
  if (typeof v !== 'string' || !v.trim() || v.length > maksimum || /[\u0000-\u001f\u007f]/.test(v)) {
    throw new TypeError(`${nama} tidak valid.`);
  }
};
const platformValid = (v: unknown): v is PlatformPerangkatWebSocket =>
  ['nusantara', 'android', 'ios', 'windows', 'macos', 'linux', 'web', 'lainnya'].includes(String(v));
const kunci = (idPerangkat: string, idSesi: string) => JSON.stringify([idPerangkat, idSesi]);

function validasiPerangkat(p: PerangkatSesiWebSocket): void {
  token(p.idPerangkat, 'ID perangkat'); token(p.idSesi, 'ID sesi'); token(p.idPengguna, 'ID pengguna');
  teks(p.namaPerangkat, 'Nama perangkat', 80);
  if (!platformValid(p.platform)) throw new TypeError('Platform perangkat tidak didukung.');
  if (p.versiAplikasi !== undefined) teks(p.versiAplikasi, 'Versi aplikasi', 40);
  for (const [nama, nilai] of [['Dibuat pada', p.dibuatPada], ['Terakhir aktif', p.terakhirAktifPada], ['Kedaluwarsa', p.kedaluwarsaPada]] as const) {
    if (!Number.isSafeInteger(nilai) || nilai < 0) throw new RangeError(`${nama} tidak valid.`);
  }
  if (p.kedaluwarsaPada <= p.terakhirAktifPada || p.dibuatPada > p.terakhirAktifPada) {
    throw new RangeError('Rentang waktu perangkat tidak konsisten.');
  }
}

/** Penyimpan lokal untuk pengujian dan mode satu proses. */
export class PenyimpanPerangkatSesiMemori implements PenyimpanPerangkatSesiWebSocket {
  private readonly data = new Map<string, PerangkatSesiWebSocket>();
  public async simpan(perangkat: PerangkatSesiWebSocket): Promise<void> {
    validasiPerangkat(perangkat);
    this.data.set(kunci(perangkat.idPerangkat, perangkat.idSesi), { ...perangkat });
  }
  public async daftar(idPengguna: string): Promise<PerangkatSesiWebSocket[]> {
    token(idPengguna, 'ID pengguna');
    return [...this.data.values()].filter(x => x.idPengguna === idPengguna).map(x => ({ ...x }));
  }
  public async hapus(idPerangkat: string, idSesi: string): Promise<boolean> {
    token(idPerangkat, 'ID perangkat'); token(idSesi, 'ID sesi');
    return this.data.delete(kunci(idPerangkat, idSesi));
  }
}

/** Kontrak eval kompatibel node-redis v4/v5. */
export interface KlienRedisPerangkatSesiWebSocket {
  eval(script: string, options: { keys: string[]; arguments: string[] }): Promise<unknown>;
}
const LUA_UPSERT = `
-- NUSANTARA_WS_DEVICE_UPSERT_V1
redis.call('HSET', KEYS[1], ARGV[1], ARGV[2])
return 1
`;
const LUA_LIST = `
-- NUSANTARA_WS_DEVICE_LIST_V1
return redis.call('HVALS', KEYS[1])
`;
const LUA_DELETE = `
-- NUSANTARA_WS_DEVICE_DELETE_V1
return redis.call('HDEL', KEYS[1], ARGV[1])
`;

/** Adapter Redis: satu hash dengan hash-tag tetap agar kompatibel Redis Cluster. */
export class PenyimpanPerangkatSesiRedis implements PenyimpanPerangkatSesiWebSocket {
  private readonly key: string;
  constructor(private readonly redis: KlienRedisPerangkatSesiWebSocket, awalan = 'nusantara:ws:devices:{cluster}:v1') {
    if (!redis || typeof redis.eval !== 'function') throw new TypeError('Klien Redis harus menyediakan eval().');
    if (!/^[a-zA-Z0-9:_-]{1,100}:\{[a-zA-Z0-9_-]{1,40}\}:v1$/.test(awalan)) throw new TypeError('Awalan Redis perangkat tidak valid.');
    this.key = `${awalan}:records`;
  }
  public async simpan(perangkat: PerangkatSesiWebSocket): Promise<void> {
    validasiPerangkat(perangkat);
    await this.redis.eval(LUA_UPSERT, { keys: [this.key], arguments: [kunci(perangkat.idPerangkat, perangkat.idSesi), JSON.stringify(perangkat)] });
  }
  public async daftar(idPengguna: string): Promise<PerangkatSesiWebSocket[]> {
    token(idPengguna, 'ID pengguna');
    const hasil = await this.redis.eval(LUA_LIST, { keys: [this.key], arguments: [] });
    if (!Array.isArray(hasil)) throw new Error('Respons daftar perangkat Redis tidak valid.');
    return hasil.map(raw => {
      if (typeof raw !== 'string') throw new Error('Data perangkat Redis bukan teks.');
      const perangkat = JSON.parse(raw) as PerangkatSesiWebSocket;
      validasiPerangkat(perangkat);
      return perangkat;
    }).filter(p => p.idPengguna === idPengguna);
  }
  public async hapus(idPerangkat: string, idSesi: string): Promise<boolean> {
    token(idPerangkat, 'ID perangkat'); token(idSesi, 'ID sesi');
    const hasil = await this.redis.eval(LUA_DELETE, { keys: [this.key], arguments: [kunci(idPerangkat, idSesi)] });
    return Number(hasil) > 0;
  }
}

/**
 * Mengikat perangkat ke sesi terverifikasi. Pencabutan dilakukan ke sumber
 * autentikasi otoritatif terlebih dahulu; baru setelah sukses koneksi diputus
 * dan catatan perangkat dihapus. Kegagalan tidak disamarkan sebagai sukses.
 */
export class PengelolaPerangkatSesiWebSocket {
  private readonly sekarang: () => number;
  private readonly masaBerlakuMs: number;
  constructor(private readonly opsi: OpsiPengelolaPerangkatSesiWebSocket) {
    if (!opsi?.penyimpan || typeof opsi.penyimpan.simpan !== 'function' ||
        typeof opsi.penyimpan.daftar !== 'function' || typeof opsi.penyimpan.hapus !== 'function' ||
        typeof opsi.cabutSesi !== 'function') throw new TypeError('Penyimpan perangkat dan pencabut sesi wajib tersedia.');
    this.sekarang = opsi.sekarang ?? Date.now;
    this.masaBerlakuMs = opsi.masaBerlakuMs ?? 30 * 24 * 60 * 60 * 1000;
    if (!Number.isSafeInteger(this.masaBerlakuMs) || this.masaBerlakuMs < 60_000 || this.masaBerlakuMs > 365 * 24 * 60 * 60 * 1000) {
      throw new RangeError('Masa berlaku perangkat harus 1 menit sampai 365 hari.');
    }
  }

  public async daftarkan(
    sesi: IdentitasSesiTerverifikasiWebSocket,
    metadata: MetadataPerangkatWebSocket
  ): Promise<PerangkatSesiWebSocket> {
    token(sesi?.idPengguna, 'ID pengguna terverifikasi'); token(sesi?.idSesi, 'ID sesi terverifikasi');
    token(metadata?.idPerangkat, 'ID perangkat'); teks(metadata?.namaPerangkat, 'Nama perangkat', 80);
    if (!platformValid(metadata?.platform)) throw new TypeError('Platform perangkat tidak didukung.');
    if (metadata.versiAplikasi !== undefined) teks(metadata.versiAplikasi, 'Versi aplikasi', 40);
    const sekarang = this.sekarang();
    if (!Number.isSafeInteger(sekarang) || sekarang < 0) throw new RangeError('Jam server tidak valid.');
    const sebelumnya = (await this.opsi.penyimpan.daftar(sesi.idPengguna))
      .find(x => x.idPerangkat === metadata.idPerangkat);
    const perangkat: PerangkatSesiWebSocket = {
      ...metadata, idSesi: sesi.idSesi, idPengguna: sesi.idPengguna,
      dibuatPada: sebelumnya?.dibuatPada ?? sekarang,
      terakhirAktifPada: sekarang, kedaluwarsaPada: sekarang + this.masaBerlakuMs,
    };
    await this.opsi.penyimpan.simpan(perangkat);
    return { ...perangkat };
  }

  public async daftarPerangkat(sesi: IdentitasSesiTerverifikasiWebSocket): Promise<PerangkatSesiWebSocket[]> {
    token(sesi?.idPengguna, 'ID pengguna terverifikasi'); token(sesi?.idSesi, 'ID sesi terverifikasi');
    const sekarang = this.sekarang();
    const daftar = await this.opsi.penyimpan.daftar(sesi.idPengguna);
    return daftar.filter(x => x.kedaluwarsaPada > sekarang)
      .sort((a, b) => b.terakhirAktifPada - a.terakhirAktifPada)
      .map(x => ({ ...x, idSesi: x.idSesi === sesi.idSesi ? x.idSesi : x.idSesi }));
  }

  public async cabutPerangkat(sesi: IdentitasSesiTerverifikasiWebSocket, idPerangkat: string): Promise<{ dicabut: number; gagal: number }> {
    token(sesi?.idPengguna, 'ID pengguna terverifikasi'); token(sesi?.idSesi, 'ID sesi terverifikasi');
    token(idPerangkat, 'ID perangkat');
    const daftar = await this.opsi.penyimpan.daftar(sesi.idPengguna);
    const target = daftar.filter(x => x.idPerangkat === idPerangkat && x.kedaluwarsaPada > this.sekarang());
    let dicabut = 0, gagal = 0;
    for (const perangkat of target) {
      try {
        await this.opsi.cabutSesi(perangkat.idSesi);
        await this.opsi.putusSesi?.(perangkat.idSesi);
        await this.opsi.penyimpan.hapus(perangkat.idPerangkat, perangkat.idSesi);
        dicabut++;
      } catch { gagal++; }
    }
    return { dicabut, gagal };
  }

  public async cabutSemuaPerangkat(sesi: IdentitasSesiTerverifikasiWebSocket, kecualiSesiSaatIni = true): Promise<{ dicabut: number; gagal: number }> {
    token(sesi?.idPengguna, 'ID pengguna terverifikasi'); token(sesi?.idSesi, 'ID sesi terverifikasi');
    const daftar = await this.opsi.penyimpan.daftar(sesi.idPengguna);
    const target = daftar.filter(x => x.kedaluwarsaPada > this.sekarang() && (!kecualiSesiSaatIni || x.idSesi !== sesi.idSesi));
    let dicabut = 0, gagal = 0;
    for (const perangkat of target) {
      try {
        await this.opsi.cabutSesi(perangkat.idSesi);
        await this.opsi.putusSesi?.(perangkat.idSesi);
        await this.opsi.penyimpan.hapus(perangkat.idPerangkat, perangkat.idSesi);
        dicabut++;
      } catch { gagal++; }
    }
    return { dicabut, gagal };
  }
}
