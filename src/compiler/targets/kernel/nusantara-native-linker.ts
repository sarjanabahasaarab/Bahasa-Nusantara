export interface SimbolDefinisiNative { readonly nama:string; readonly offset:number; readonly ukuran:number; }
export interface RelokasiNative { readonly offset:number; readonly simbol:string; readonly tipe:'R_X86_64_64'|'R_X86_64_PC32'|'R_X86_64_PLT32'; readonly addend:number; }
export interface UnitObjekNative { readonly nama:string; readonly kode:Uint8Array; readonly simbol:readonly SimbolDefinisiNative[]; readonly relokasi:readonly RelokasiNative[]; }
export interface HasilLinkNative { readonly kode:Uint8Array; readonly alamatSimbol:ReadonlyMap<string,bigint>; readonly entryOffset:number; }
export interface OpsiLinkNative { readonly alamatDasar:bigint; readonly simbolEntry:string; readonly alignment?:number; }

/** Linker deterministik minimal untuk objek x86-64 đã được lowering. */
export class LinkerNativeNusantara {
  public tautkan(units:readonly UnitObjekNative[],opsi:OpsiLinkNative):HasilLinkNative {
    const alignment=opsi.alignment??16;
    if(!Number.isSafeInteger(alignment)||alignment<1||(alignment&(alignment-1))!==0)throw new RangeError('Alignment linker harus pangkat dua.');
    let total=0;const bases:number[]=[];
    for(const u of units){if(!(u.kode instanceof Uint8Array)||u.kode.length===0)throw new Error('Unit objek kosong.');total=Math.ceil(total/alignment)*alignment;bases.push(total);total+=u.kode.length;}
    if(!Number.isSafeInteger(total))throw new RangeError('Ukuran hasil link melampaui batas aman.');
    const code=new Uint8Array(total),symbols=new Map<string,bigint>();
    units.forEach((u,i)=>{code.set(u.kode,bases[i]);for(const s of u.simbol){if(!s.nama||!Number.isSafeInteger(s.offset)||s.offset<0||s.offset+s.ukuran>u.kode.length)throw new Error('Definisi simbol di luar bagian kode.');if(symbols.has(s.nama))throw new Error('Simbol ganda: '+s.nama);symbols.set(s.nama,opsi.alamatDasar+BigInt(bases[i]+s.offset));}});
    const entry=symbols.get(opsi.simbolEntry);if(entry===undefined)throw new Error('Simbol entry tidak ditemukan: '+opsi.simbolEntry);
    units.forEach((u,i)=>{for(const r of u.re lokasi??[]){const S=symbols.get(r.simbol);if(S===undefined)throw new Error('Simbol eksternal tidak terdefinisi: '+r.simbol);const patch=bases[i]+r.offset;if(!Number.isSafeInteger(r.offset)||r.offset<0||patch+ (r.tipe==='R_X86_64_64'?8:4)>code.length)throw new RangeError('Offset relokasi di luar kode.');const P=opsi.alamatDasar+BigInt(patch);const A=BigInt(r.addend);const v=new DataView(code.buffer);if(r.tipe==='R_X86_64_64'){const value=S+A;if(value<0n||value>0xffffffffffffffffn)throw new RangeError('Relokasi 64-bit overflow.');v.setBigUint64(patch,value,true);}else{const value=S+A-P;if(value< -0x80000000n||value>0x7fffffffn)throw new RangeError('Relokasi PC-relative signed 32-bit overflow.');v.setInt32(patch,Number(value),true);}}});
    return Object.freeze({kode:code,alamatSimbol:symbols,entryOffset:Number(entry-opsi.alamatDasar)});
  }
}
