/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Fase 463/467 — jurnal replay dan outbox atomik Redis untuk pemulihan gap/publikasi.
 */
import { sha256Hex } from '../../autentikasi/kriptoAman';

export type EksekutorJurnalPesanRedis = (argumen: readonly string[]) => Promise<unknown>;
export interface PesanReplayRealtime<T = unknown> {
  id: string;
  ruang: string;
  urutan: number;
  dibuatPada: number;
  muatan: T;
}
export interface HasilReplayPesanRealtime<T = unknown> {
  ruang: string;
  urutanAwal: number;
  urutanAkhir: number;
  adaGap: boolean;
  pesan: PesanReplayRealtime<T>[];
}
export interface OpsiJurnalPesanRedis {
  jalankanRedis: EksekutorJurnalPesanRedis;
  awalanKunci?: string;
  kapasitasPerRuang?: number;
  ttlMs?: number;
  batasUkuranMuatanByte?: number;
}
const LUA_TAMBAH = `
-- NUSANTARA_REALTIME_REPLAY_APPEND_V463
local rows=redis.call('LRANGE',KEYS[1],0,-1)
for _,raw in ipairs(rows) do
  local ok,item=pcall(cjson.decode,raw)
  if ok and item.id==ARGV[1] then return cjson.encode({duplikat=true,pesan=item}) end
end
local seq=redis.call('INCR',KEYS[2])
local item={id=ARGV[1],ruang=ARGV[2],urutan=seq,dibuatPada=tonumber(ARGV[3]),muatan=cjson.decode(ARGV[4])}
local encoded=cjson.encode(item)
redis.call('RPUSH',KEYS[1],encoded)
-- Jurnal dan outbox ditulis dalam satu transaksi Lua; relay dapat retry setelah crash.
redis.call('XADD',KEYS[3],'*','id',item.id,'ruang',item.ruang,'urutan',tostring(item.urutan),'pesan',encoded)
redis.call('LTRIM',KEYS[1],-tonumber(ARGV[5]),-1)
redis.call('PEXPIRE',KEYS[1],ARGV[6]); redis.call('PEXPIRE',KEYS[2],ARGV[6])
return cjson.encode({duplikat=false,pesan=item})
`;
const LUA_REPLAY = `
-- NUSANTARA_REALTIME_REPLAY_READ_V463
local rows=redis.call('LRANGE',KEYS[1],0,-1)
local messages={}; local earliest=nil; local latest=tonumber(ARGV[1])
for _,raw in ipairs(rows) do
  local ok,item=pcall(cjson.decode,raw)
  if ok and type(item.urutan)=='number' then
    if not earliest or item.urutan<earliest then earliest=item.urutan end
    if item.urutan>latest and #messages<tonumber(ARGV[2]) then table.insert(messages,item) end
  end
end
local gap=false
if earliest and latest<earliest-1 then gap=true end
return cjson.encode({urutanAwal=earliest or 0,urutanAkhir=(#rows>0 and cjson.decode(rows[#rows]).urutan or 0),adaGap=gap,pesan=messages})
`;
const teks=(v:unknown):string|null=>typeof v==='string'?v:v instanceof Uint8Array?new TextDecoder().decode(v):null;
const validasiTeks=(v:unknown,nama:string,maks:number)=>{if(typeof v!=='string'||!v.trim()||v.length>maks)throw new TypeError(`${nama} tidak valid.`);};
const validasiRuang=(v:string)=>{validasiTeks(v,'Ruang',128);if(/[\x00-\x1f\x7f]/.test(v))throw new TypeError('Nama ruang mengandung karakter kontrol.');return v.trim();};
const ukuranByte=(v:string)=>new TextEncoder().encode(v).byteLength;

/** Jurnal replay bersifat bounded per ruang; Redis harus memakai primary yang konsisten. */
export class JurnalReplayPesanRealtimeRedis {
  private readonly awalan:string;
  private readonly kapasitas:number;
  private readonly ttl:number;
  private readonly batasMuatan:number;
  constructor(private readonly opsi:OpsiJurnalPesanRedis){
    if(typeof opsi?.jalankanRedis!=='function')throw new TypeError('jalankanRedis wajib disediakan.');
    this.awalan=opsi.awalanKunci??'nusantara:realtime:replay';
    if(!/^[a-zA-Z0-9:_-]{1,80}$/.test(this.awalan))throw new TypeError('Awalan kunci tidak valid.');
    this.kapasitas=opsi.kapasitasPerRuang??1000;
    this.ttl=opsi.ttlMs??3_600_000;
    this.batasMuatan=opsi.batasUkuranMuatanByte??65_536;
    if(!Number.isSafeInteger(this.kapasitas)||this.kapasitas<10||this.kapasitas>10_000)throw new RangeError('Kapasitas harus 10–10000 pesan.');
    if(!Number.isSafeInteger(this.ttl)||this.ttl<1000||this.ttl>604_800_000)throw new RangeError('TTL harus 1 detik–7 hari.');
    if(!Number.isSafeInteger(this.batasMuatan)||this.batasMuatan<1||this.batasMuatan>1_048_576)throw new RangeError('Batas muatan harus 1 byte–1 MiB.');
  }
  private kunci(ruang:string){const tag=sha256Hex(ruang);return [`${this.awalan}:{${tag}}:pesan`,`${this.awalan}:{${tag}}:urutan`];}
  public async tambah<T>(input:{ruang:string;id:string;dibuatPada:number;muatan:T}):Promise<{duplikat:boolean;pesan:PesanReplayRealtime<T>}>{
    const ruang=validasiRuang(input?.ruang);validasiTeks(input.id,'ID pesan',128);
    if(!Number.isSafeInteger(input.dibuatPada)||input.dibuatPada<0)throw new RangeError('Waktu pesan tidak valid.');
    let json:string;try{const hasilSerialisasi=JSON.stringify(input.muatan);if(typeof hasilSerialisasi!=='string')throw new Error();json=hasilSerialisasi;}catch{throw new TypeError('Muatan pesan harus dapat diserialisasi sebagai JSON.');}
    if(ukuranByte(json)>this.batasMuatan)throw new RangeError('Muatan pesan melampaui batas ukuran.');
    const [stream,sequence]=this.kunci(ruang);
    const outbox=stream.replace(/:pesan$/, ':outbox');
    const raw=await this.opsi.jalankanRedis(['EVAL',LUA_TAMBAH,'3',stream,sequence,outbox,input.id,ruang,String(input.dibuatPada),json,String(this.kapasitas),String(this.ttl)]);
    const hasil=teks(raw);if(!hasil)throw new Error('Respons Redis tambah pesan tidak valid.');
    const parsed=JSON.parse(hasil) as {duplikat:boolean;pesan:PesanReplayRealtime<T>};
    if(typeof parsed.duplikat!=='boolean'||!parsed.pesan||parsed.pesan.id!==input.id||parsed.pesan.ruang!==ruang||!Number.isSafeInteger(parsed.pesan.urutan))throw new Error('Rekaman replay Redis tidak valid.');
    return parsed;
  }
  public async replay<T>(ruangInput:string, setelahUrutan:number, batas=100):Promise<HasilReplayPesanRealtime<T>>{
    const ruang=validasiRuang(ruangInput);
    if(!Number.isSafeInteger(setelahUrutan)||setelahUrutan<0)throw new RangeError('Urutan cursor tidak valid.');
    if(!Number.isSafeInteger(batas)||batas<1||batas>500)throw new RangeError('Batas replay harus 1–500 pesan.');
    const [stream]=this.kunci(ruang);
    const raw=await this.opsi.jalankanRedis(['EVAL',LUA_REPLAY,'1',stream,String(setelahUrutan),String(batas)]);
    const hasil=teks(raw);if(!hasil)throw new Error('Respons Redis replay tidak valid.');
    const parsed=JSON.parse(hasil) as HasilReplayPesanRealtime<T>;
    if(!Array.isArray(parsed.pesan)||typeof parsed.adaGap!=='boolean'||!Number.isSafeInteger(parsed.urutanAwal)||!Number.isSafeInteger(parsed.urutanAkhir))throw new Error('Hasil replay Redis tidak lengkap.');
    for(const pesan of parsed.pesan){if(pesan.ruang!==ruang||!Number.isSafeInteger(pesan.urutan)||pesan.urutan<=setelahUrutan)throw new Error('Urutan hasil replay tidak valid.');}
    return {...parsed,ruang};
  }
}
