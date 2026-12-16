/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Fase 441 — adapter Redis untuk tiket WebSocket lintas proses.
 *
 * Semua mutasi dijalankan dalam satu EVAL Lua agar konsumsi tiket dan
 * pencabutan sesi bersifat atomik pada Redis primary yang sama.
 */
import { acakHex, sha256Hex } from '../../autentikasi/kriptoAman';
import {
  KlaimTiketWebSocket,
  OpsiPenerbitanTiketWebSocket,
} from './websocketTicketStore';

/** Adapter tipis: kirim array sebagai perintah Redis, misalnya client.sendCommand(args). */
export type EksekutorPerintahRedis = (argumen: readonly string[]) => Promise<unknown>;

export interface OpsiPenyimpananTiketWebSocketRedis {
  jalankanRedis: EksekutorPerintahRedis;
  awalanKunci?: string;
  masaBerlakuDefaultMs?: number;
  masaBerlakuMaksimumMs?: number;
  buatRahasia?: () => string;
}

const LUA_TERBITKAN = `
local revoked = redis.call('GET', KEYS[3])
if revoked then return -1 end
local created = redis.call('SET', KEYS[1], ARGV[1], 'PX', ARGV[2], 'NX')
if not created then return 0 end
redis.call('SADD', KEYS[2], ARGV[3])
redis.call('PEXPIRE', KEYS[2], ARGV[4])
return 1
`;

const LUA_KONSUMSI = `
local raw = redis.call('GET', KEYS[1])
if not raw then return false end
redis.call('DEL', KEYS[1])
redis.call('SREM', KEYS[2], ARGV[1])
if redis.call('GET', KEYS[3]) then return false end
local ok, claims = pcall(cjson.decode, raw)
if not ok then return false end
if tonumber(claims.kedaluwarsaPada) <= tonumber(ARGV[2]) then return false end
if claims.cakupan ~= ARGV[3] then return false end
if ARGV[4] ~= '' and claims.idSesi ~= ARGV[4] then return false end
return cjson.encode(claims)
`;

const LUA_CABUT_SESI = `
local hashes = redis.call('SMEMBERS', KEYS[1])
local removed = 0
for _, hash in ipairs(hashes) do
  removed = removed + redis.call('DEL', ARGV[1] .. ':tiket:' .. hash)
end
redis.call('DEL', KEYS[1])
redis.call('SET', KEYS[2], '1', 'PX', ARGV[2])
return removed
`;

const validasiTeks = (nilai: string, nama: string): void => {
  if (typeof nilai !== 'string' || nilai.trim().length === 0 || nilai.length > 256) {
    throw new TypeError(`${nama} wajib berupa teks 1–256 karakter.`);
  }
};

const angkaAman = (nilai: number, nama: string): void => {
  if (!Number.isSafeInteger(nilai) || nilai < 1) throw new RangeError(`${nama} tidak valid.`);
};

const keTeks = (nilai: unknown): string | null => {
  if (typeof nilai === 'string') return nilai;
  if (nilai instanceof Uint8Array) return new TextDecoder().decode(nilai);
  return null;
};

/**
 * Penyimpanan tiket Redis. Gunakan satu Redis primary/cluster slot untuk semua
 * kunci satu sesi; hash-tag Redis menjaga kunci sesi berada dalam slot sama.
 */
export class PenyimpananTiketWebSocketRedis {
  private readonly jalankanRedis: EksekutorPerintahRedis;
  private readonly awalan: string;
  private readonly masaBerlakuDefaultMs: number;
  private readonly masaBerlakuMaksimumMs: number;
  private readonly buatRahasia: () => string;

  constructor(opsi: OpsiPenyimpananTiketWebSocketRedis) {
    if (typeof opsi?.jalankanRedis !== 'function') throw new TypeError('jalankanRedis wajib disediakan.');
    this.jalankanRedis = opsi.jalankanRedis;
    this.awalan = opsi.awalanKunci || 'nusantara:ws';
    if (!/^[a-zA-Z0-9:_-]{1,100}$/.test(this.awalan)) throw new TypeError('Awalan kunci Redis tidak valid.');
    this.masaBerlakuDefaultMs = opsi.masaBerlakuDefaultMs ?? 30_000;
    this.masaBerlakuMaksimumMs = opsi.masaBerlakuMaksimumMs ?? 120_000;
    angkaAman(this.masaBerlakuDefaultMs, 'masaBerlakuDefaultMs');
    angkaAman(this.masaBerlakuMaksimumMs, 'masaBerlakuMaksimumMs');
    if (this.masaBerlakuMaksimumMs < this.masaBerlakuDefaultMs) throw new RangeError('TTL maksimum lebih kecil dari TTL default.');
    this.buatRahasia = opsi.buatRahasia || (() => acakHex(32));
  }

  private kunciSesi(idSesi: string): string {
    // Hash-tag memastikan index dan marker revokasi sesi satu slot di Redis Cluster.
    return `${this.awalan}:{${sha256Hex(idSesi)}}`;
  }

  public async terbitkan(opsi: OpsiPenerbitanTiketWebSocket): Promise<{ tiket: string; kedaluwarsaPada: number }> {
    validasiTeks(opsi.idPengguna, 'idPengguna');
    validasiTeks(opsi.idSesi, 'idSesi');
    validasiTeks(opsi.cakupan, 'cakupan');
    const ttl = opsi.masaBerlakuMs ?? this.masaBerlakuDefaultMs;
    angkaAman(ttl, 'masaBerlakuMs');
    if (ttl > this.masaBerlakuMaksimumMs) throw new RangeError('Masa berlaku tiket melampaui kebijakan.');
    const rahasia = this.buatRahasia();
    if (!/^[a-f0-9]{64}$/i.test(rahasia)) throw new Error('Generator tiket harus menghasilkan 256-bit hex.');
    const hash = sha256Hex(rahasia);
    const kedaluwarsaPada = Date.now() + ttl;
    const klaim: KlaimTiketWebSocket = {
      idPengguna: opsi.idPengguna, idSesi: opsi.idSesi,
      cakupan: opsi.cakupan, kedaluwarsaPada,
    };
    const sesi = this.kunciSesi(opsi.idSesi);
    const kunciTiket = `${sesi}:tiket:${hash}`;
    const hasil = await this.jalankanRedis([
      'EVAL', LUA_TERBITKAN, '3',
      kunciTiket, `${sesi}:indeks`, `${sesi}:dicabut`,
      JSON.stringify(klaim), String(ttl), hash, String(this.masaBerlakuMaksimumMs),
    ]);
    if (Number(hasil) === -1) throw new Error('Sesi telah dicabut.');
    if (Number(hasil) !== 1) throw new Error('Tiket tidak dapat diterbitkan (benturan atau kegagalan Redis).');
    try {
      await this.jalankanRedis(['SET', `${this.awalan}:meta:${hash}`, sesi, 'PX', String(ttl)]);
    } catch (error) {
      await this.jalankanRedis(['DEL', kunciTiket]);
      await this.jalankanRedis(['SREM', `${sesi}:indeks`, hash]);
      throw error;
    }
    return { tiket: rahasia, kedaluwarsaPada };
  }

  public async validasiDanKonsumsi(
    rahasia: string,
    konteks: { cakupan: string; idSesi?: string },
  ): Promise<KlaimTiketWebSocket | null> {
    if (typeof rahasia !== 'string' || !/^[a-f0-9]{64}$/i.test(rahasia) ||
        typeof konteks?.cakupan !== 'string') return null;
    const hash = sha256Hex(rahasia);
    // Cari sesi pemilik secara internal tidak dimungkinkan dari hash saja.
    // Indeks tiket menyimpan session key agar validasi tidak memerlukan SCAN.
    const metadata = await this.jalankanRedis(['GET', `${this.awalan}:meta:${hash}`]);
    const sesiId = keTeks(metadata);
    if (!sesiId) return null;
    const sesi = sesiId;
    const sekarang = Date.now();
    const hasil = await this.jalankanRedis([
      'EVAL', LUA_KONSUMSI, '3',
      `${sesi}:tiket:${hash}`, `${sesi}:indeks`, `${sesi}:dicabut`,
      hash, String(sekarang), konteks.cakupan, konteks.idSesi || '',
    ]);
    // Hapus metadata sekalipun tiket salah cakupan/sesi atau sudah dikonsumsi.
    await this.jalankanRedis(['DEL', `${this.awalan}:meta:${hash}`]);
    const teks = keTeks(hasil);
    if (!teks) return null;
    try {
      const klaim = JSON.parse(teks) as KlaimTiketWebSocket;
      if (konteks.idSesi !== undefined && klaim.idSesi !== konteks.idSesi) return null;
      return klaim;
    } catch {
      return null;
    }
  }

  public async cabutSesi(idSesi: string): Promise<number> {
    validasiTeks(idSesi, 'idSesi');
    const sesi = this.kunciSesi(idSesi);
    const hasil = await this.jalankanRedis([
      'EVAL', LUA_CABUT_SESI, '2',
      `${sesi}:indeks`, `${sesi}:dicabut`,
      `${sesi}:tiket:`, String(this.masaBerlakuMaksimumMs),
    ]);
    return Number(hasil) || 0;
  }

  public buatAutentikator(cakupan = 'ws:connect') {
    return async (token: string, _tajuk: Record<string, string>) => {
      const klaim = await this.validasiDanKonsumsi(token, { cakupan });
      if (!klaim) return null;
      return {
        idPengguna: klaim.idPengguna,
        peran: 'pengguna',
        metadata: { idSesi: klaim.idSesi },
      };
    };
  }
}
