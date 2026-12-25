export interface OpsiELFExecutable { readonly kode:Uint8Array; readonly alamatDasar?:bigint; readonly entryOffset:number; }
/** Membentuk ELF64 ET_EXEC satu segmen PT_LOAD RX untuk uji user-mode sederhana. */
export class PembuatExecutableELF64 {
  public buat(o:OpsiELFExecutable):Uint8Array {
    const base=o.alamatDasar??0x400000n;
    if(!(o.kode instanceof Uint8Array)||o.kode.length===0)throw new Error('Kode executable kosong.');
    if(!Number.isSafeInteger(o.entryOffset)||o.entryOffset<0||o.entryOffset>=o.kode.length)throw new RangeError('Entry offset di luar kode.');
    if(base<0n||base>0x00007ffffffff000n)throw new RangeError('Alamat dasar user tidak canonical.');
    const offset=0x1000,total=offset+o.kode.length;
    if(base+BigInt(total)>0x00007ffffffffffen)throw new RangeError('Segmen executable melampaui ruang alamat user canonical.');
    const out=new Uint8Array(total),v=new DataView(out.buffer);
    out.set([127,69,76,70,2,1,1]);
    v.setUint16(16,2,true);v.setUint16(18,62,true);v.setUint32(20,1,true);
    v.setBigUint64(24,base+BigInt(offset+o.entryOffset),true);v.setBigUint64(32,64n,true);
    v.setUint16(52,64,true);v.setUint16(54,56,true);v.setUint16(56,1,true);
    v.setUint32(64,1,true);v.setUint32(68,5,true);v.setBigUint64(72,BigInt(offset),true);
    v.setBigUint64(80,base+BigInt(offset),true);v.setBigUint64(88,base+BigInt(offset),true);
    v.setBigUint64(96,BigInt(o.kode.length),true);v.setBigUint64(104,BigInt(o.kode.length),true);v.setBigUint64(112,0x1000n,true);
    out.set(o.kode,offset);return out;
  }
}
