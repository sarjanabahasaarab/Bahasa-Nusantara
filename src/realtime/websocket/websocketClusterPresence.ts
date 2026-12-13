/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 448 — lease kehadiran node dan rekonsiliasi koneksi WebSocket lintas server.
 *
 * Kehadiran adalah metadata sementara, bukan socket yang dapat dipindahkan.
 * Setiap proses server memakai idInstans baru agar koneksi proses lama tidak
 * dianggap hidup kembali setelah node restart.
 */

export interface IdentitasNodeWebSocket {
  idNode: string;
  idInstans: string;
}

export interface KoneksiWebSocketTerdaftar extends IdentitasNodeWebSocket {
  idSesi: string;
  idKoneksi: string;
  kedaluwarsaPada: number;
}

export interface HasilRekonsiliasiWebSocket {
  nodeAktif: IdentitasNodeWebSocket[];
  koneksiAktif: KoneksiWebSocketTerdaftar[];
  koneksiDibuang: number;
}

export interface PenyimpanKehadiranWebSocket {
  perbaruiNode(identitas: IdentitasNodeWebSocket, sekarang: number, ttlMs: number): Promise<void>;
  daftarkanKoneksi(koneksi: KoneksiWebSocketTerdaftar, sekarang: number): Promise<void>;
  hapusKoneksi(koneksi: Pick<KoneksiWebSocketTerdaftar, 'idNode' | 'idInstans' | 'idSesi' | 'idKoneksi'>): Promise<void>;
  rekonsiliasi(sekarang: number): Promise<HasilRekonsiliasiWebSocket>;
}

const validasiToken: (nilai: unknown, nama: string) => asserts nilai is string = (nilai, nama) => {
  if (typeof nilai !== 'string' || nilai.length < 1 || nilai.length > 128 ||
      !/^[a-zA-Z0-9._-]+$/.test(nilai)) {
    throw new TypeError(`${nama} tidak valid.`);
  }
};
const validasiWaktu = (nilai: number, nama: string) => {
  if (!Number.isSafeInteger(nilai) || nilai < 0) throw new RangeError(`${nama} harus bilangan bulat positif.`);
};
const kunciNode = (x: IdentitasNodeWebSocket) => `${x.idNode}:${x.idInstans}`;
const kunciKoneksi = (x: Pick<KoneksiWebSocketTerdaftar, 'idNode' | 'idInstans' | 'idSesi' | 'idKoneksi'>) =>
  JSON.stringify({ idNode: x.idNode, idInstans: x.idInstans, idSesi: x.idSesi, idKoneksi: x.idKoneksi });

function validasiIdentitas(x: IdentitasNodeWebSocket): void {
  validasiToken(x?.idNode, 'ID node');
  validasiToken(x?.idInstans, 'ID instans');
}
function validasiKoneksi(x: KoneksiWebSocketTerdaftar): void {
  validasiIdentitas(x);
  validasiToken(x.idSesi, 'ID sesi');
  validasiToken(x.idKoneksi, 'ID koneksi');
  validasiWaktu(x.kedaluwarsaPada, 'Waktu kedaluwarsa');
}

/** Penyimpan deterministik untuk pengujian dan pengembangan satu proses. */
export class PenyimpanKehadiranWebSocketMemori implements PenyimpanKehadiranWebSocket {
  private readonly node = new Map<string, { identitas: IdentitasNodeWebSocket; kedaluwarsaPada: number }>();
  private readonly koneksi = new Map<string, KoneksiWebSocketTerdaftar>();

  public async perbaruiNode(identitas: IdentitasNodeWebSocket, sekarang: number, ttlMs: number): Promise<void> {
    validasiIdentitas(identitas); validasiWaktu(sekarang, 'Waktu sekarang');
    if (!Number.isSafeInteger(ttlMs) || ttlMs < 1000 || ttlMs > 86_400_000) throw new RangeError('TTL node harus 1 detik sampai 24 jam.');
    // ID node yang sama dengan generasi proses baru menggantikan heartbeat lama.
    for (const [key, value] of this.node) {
      if (value.identitas.idNode === identitas.idNode && key !== kunciNode(identitas)) this.node.delete(key);
    }
    this.node.set(kunciNode(identitas), { identitas: { ...identitas }, kedaluwarsaPada: sekarang + ttlMs });
  }

  public async daftarkanKoneksi(koneksi: KoneksiWebSocketTerdaftar, sekarang: number): Promise<void> {
    validasiKoneksi(koneksi); validasiWaktu(sekarang, 'Waktu sekarang');
    if (koneksi.kedaluwarsaPada <= sekarang) throw new RangeError('Lease koneksi harus masih berlaku.');
    this.koneksi.set(kunciKoneksi(koneksi), { ...koneksi });
  }

  public async hapusKoneksi(koneksi: Pick<KoneksiWebSocketTerdaftar, 'idNode' | 'idInstans' | 'idSesi' | 'idKoneksi'>): Promise<void> {
    validasiIdentitas(koneksi);
    validasiToken(koneksi.idSesi, 'ID sesi'); validasiToken(koneksi.idKoneksi, 'ID koneksi');
    this.koneksi.delete(kunciKoneksi(koneksi));
  }

  public async rekonsiliasi(sekarang: number): Promise<HasilRekonsiliasiWebSocket> {
    validasiWaktu(sekarang, 'Waktu sekarang');
    for (const [key, value] of this.node) if (value.kedaluwarsaPada <= sekarang) this.node.delete(key);
    const nodeAktif = new Set(this.node.keys());
    let koneksiDibuang = 0;
    for (const [key, value] of this.koneksi) {
      if (value.kedaluwarsaPada <= sekarang || !nodeAktif.has(kunciNode(value))) {
        this.koneksi.delete(key); koneksiDibuang++;
      }
    }
    return {
      nodeAktif: [...this.node.values()].map(x => ({ ...x.identitas })),
      koneksiAktif: [...this.koneksi.values()].map(x => ({ ...x })),
      koneksiDibuang,
    };
  }
}

/** Bentuk minimal node-redis v4/v5: eval(script, { keys, arguments }). */
export interface KlienRedisKehadiranWebSocket {
  eval(script: string, options: { keys: string[]; arguments: string[] }): Promise<unknown>;
}

const LUA_HEARTBEAT = `
-- NUSANTARA_WS_PRESENCE_HEARTBEAT_V1
local members = redis.call('ZRANGE', KEYS[1], 0, -1)
local prefix = ARGV[3] .. ':'
for _, member in ipairs(members) do
  if string.sub(member, 1, string.len(prefix)) == prefix and member ~= ARGV[1] then
    redis.call('ZREM', KEYS[1], member)
  end
end
redis.call('ZADD', KEYS[1], ARGV[2], ARGV[1])
return 1
`;
const LUA_REGISTER = `
-- NUSANTARA_WS_PRESENCE_REGISTER_V1
redis.call('ZADD', KEYS[1], ARGV[2], ARGV[1])
return 1
`;
const LUA_REMOVE = `
-- NUSANTARA_WS_PRESENCE_REMOVE_V1
return redis.call('ZREM', KEYS[1], ARGV[1])
`;
const LUA_RECONCILE = `
-- NUSANTARA_WS_PRESENCE_RECONCILE_V1
local now = tonumber(ARGV[1])
redis.call('ZREMRANGEBYSCORE', KEYS[1], '-inf', now)
local removed = redis.call('ZREMRANGEBYSCORE', KEYS[2], '-inf', now)
local entries = redis.call('ZRANGE', KEYS[2], 0, -1)
for _, raw in ipairs(entries) do
  local item = cjson.decode(raw)
  local nodeKey = item.idNode .. ':' .. item.idInstans
  if not redis.call('ZSCORE', KEYS[1], nodeKey) then
    redis.call('ZREM', KEYS[2], raw)
    removed = removed + 1
  end
end
return { redis.call('ZRANGE', KEYS[1], 0, -1), redis.call('ZRANGE', KEYS[2], 0, -1), removed }
`;

/**
 * Adapter Redis lintas server. Semua key memakai hash-tag yang sama agar
 * operasi Lua kompatibel dengan Redis Cluster. Rekonsiliasi membuang lease
 * kedaluwarsa dan koneksi dari generasi proses yang sudah tidak hidup.
 */
export class PenyimpanKehadiranWebSocketRedis implements PenyimpanKehadiranWebSocket {
  private readonly nodeKey: string;
  private readonly connectionKey: string;
  constructor(private readonly redis: KlienRedisKehadiranWebSocket, awalan = 'nusantara:ws:presence:{cluster}:v1') {
    if (!redis || typeof redis.eval !== 'function') throw new TypeError('Klien Redis harus menyediakan eval().');
    if (!/^[a-zA-Z0-9:_-]{1,100}:\{[a-zA-Z0-9_-]{1,40}\}:v1$/.test(awalan)) {
      throw new TypeError('Awalan Redis harus memiliki hash-tag cluster dan versi v1.');
    }
    this.nodeKey = `${awalan}:nodes`;
    this.connectionKey = `${awalan}:connections`;
  }

  public async perbaruiNode(identitas: IdentitasNodeWebSocket, sekarang: number, ttlMs: number): Promise<void> {
    validasiIdentitas(identitas); validasiWaktu(sekarang, 'Waktu sekarang');
    if (!Number.isSafeInteger(ttlMs) || ttlMs < 1000 || ttlMs > 86_400_000) throw new RangeError('TTL node harus 1 detik sampai 24 jam.');
    await this.redis.eval(LUA_HEARTBEAT, { keys: [this.nodeKey], arguments: [kunciNode(identitas), String(sekarang + ttlMs), identitas.idNode] });
  }

  public async daftarkanKoneksi(koneksi: KoneksiWebSocketTerdaftar, sekarang: number): Promise<void> {
    validasiKoneksi(koneksi); validasiWaktu(sekarang, 'Waktu sekarang');
    if (koneksi.kedaluwarsaPada <= sekarang) throw new RangeError('Lease koneksi harus masih berlaku.');
    await this.redis.eval(LUA_REGISTER, { keys: [this.connectionKey], arguments: [kunciKoneksi(koneksi), String(koneksi.kedaluwarsaPada)] });
  }

  public async hapusKoneksi(koneksi: Pick<KoneksiWebSocketTerdaftar, 'idNode' | 'idInstans' | 'idSesi' | 'idKoneksi'>): Promise<void> {
    validasiIdentitas(koneksi); validasiToken(koneksi.idSesi, 'ID sesi'); validasiToken(koneksi.idKoneksi, 'ID koneksi');
    await this.redis.eval(LUA_REMOVE, { keys: [this.connectionKey], arguments: [kunciKoneksi(koneksi)] });
  }

  public async rekonsiliasi(sekarang: number): Promise<HasilRekonsiliasiWebSocket> {
    validasiWaktu(sekarang, 'Waktu sekarang');
    const hasil = await this.redis.eval(LUA_RECONCILE, {
      keys: [this.nodeKey, this.connectionKey], arguments: [String(sekarang)],
    });
    if (!Array.isArray(hasil) || !Array.isArray(hasil[0]) || !Array.isArray(hasil[1])) {
      throw new Error('Respons rekonsiliasi Redis tidak sesuai kontrak.');
    }
    const nodeAktif: IdentitasNodeWebSocket[] = (hasil[0] as unknown[]).map(raw => {
      if (typeof raw !== 'string') throw new Error('Identitas node Redis tidak valid.');
      const split = raw.indexOf(':');
      if (split < 1) throw new Error('Identitas node Redis rusak.');
      return { idNode: raw.slice(0, split), idInstans: raw.slice(split + 1) };
    });
    const koneksiAktif: KoneksiWebSocketTerdaftar[] = (hasil[1] as unknown[]).map(raw => {
      if (typeof raw !== 'string') throw new Error('Koneksi Redis tidak valid.');
      const item = JSON.parse(raw) as KoneksiWebSocketTerdaftar;
      validasiKoneksi(item);
      return item;
    });
    const koneksiDibuang = Number(hasil[2]);
    if (!Number.isSafeInteger(koneksiDibuang) || koneksiDibuang < 0) throw new Error('Jumlah koneksi dibuang Redis tidak valid.');
    return { nodeAktif, koneksiAktif, koneksiDibuang };
  }
}

/** Pembantu untuk memastikan satu node selalu memakai identitas generasi proses baru. */
export function buatIdentitasInstansWebSocket(idNode: string, idInstans: string): IdentitasNodeWebSocket {
  const hasil = { idNode, idInstans };
  validasiIdentitas(hasil);
  return hasil;
}
