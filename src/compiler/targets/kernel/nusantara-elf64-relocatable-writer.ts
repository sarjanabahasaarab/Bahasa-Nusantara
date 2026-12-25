/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Phase 615 — ELF64 ET_REL writer dengan .rela.text.
 */
export type TipeRelokasiX64 = 'R_X86_64_64' | 'R_X86_64_PC32' | 'R_X86_64_PLT32';
export interface SimbolObjekX64 { readonly nama:string; readonly offset?:number; readonly ukuran?:number; readonly eksternal?:boolean; }
export interface RelokasiObjekX64 { readonly offset:number; readonly simbol:string; readonly tipe:TipeRelokasiX64; readonly addend:number; }
export interface OpsiELF64Relokasi { readonly namaFungsi:string; readonly kode:Uint8Array; readonly simbolTambahan?:readonly SimbolObjekX64[]; readonly relokasi?:readonly RelokasiObjekX64[]; }
const align=(n:number,a:number)=>Math.ceil(n/a)*a;
export class PenulisObjekELF64Relokasi {
  public tulis(o:OpsiELF64Relokasi):Uint8Array {
    if(!/^[A-Za-z_.$][A-Za-z0-9_.$]*$/u.test(o.namaFungsi)||!(o.kode instanceof Uint8Array)||o.kode.length===0) throw new Error('Fungsi atau kode objek tidak valid.');
    const names=[o.namaFungsi,...(o.simbolTambahan??[]).map(s=>s.nama)];
    if(new Set(names).size!==names.length||names.some(n=>!/^[A-Za-z_.$][A-Za-z0-9_.$]*$/u.test(n))) throw new Error('Nama simbol duplikat atau tidak valid.');
    const syms:SimbolObjekX64[]=[{nama:o.namaFungsi,offset:0,ukuran:o.kode.length},...(o.simbolTambahan??[])];
    const symIndex=new Map(syms.map((s,i)=>[s.nama,i+1]));
    const rel=o.relokasi??[];
    for(const r of rel){if(!Number.isSafeInteger(r.offset)||r.offset<0||r.offset+4>o.kode.length||!symIndex.has(r.simbol))throw new Error('Relokasi mengacu ke simbol/offset tidak valid.');}
    const strBytes=[0],strOff=new Map<string,number>();
    for(const s of syms){strOff.set(s.nama,strBytes.length);strBytes.push(...new TextEncoder().encode(s.nama),0);}
    const shNames=['','.text','.rela.text','.shstrtab','.symtab','.strtab'];
    const shBytes=[0],shOff=new Map<string,number>();
    for(const n of shNames.slice(1)){shOff.set(n,shBytes.length);shBytes.push(...new TextEncoder().encode(n),0);}
    const textOff=64, relaOff=align(textOff+o.kode.length,8), relaSize=rel.length*24;
    const shstrOff=relaOff+relaSize, symOff=align(shstrOff+shBytes.length,8);
    const symCount=syms.length+1, symSize=symCount*24, strOff=symOff+symSize, shOffFile=align(strOff+strBytes.length,8);
    const total=shOffFile+6*64;if(!Number.isSafeInteger(total))throw new RangeError('Objek ELF terlalu besar.');
    const out=new Uint8Array(total),v=new DataView(out.buffer);out.set([127,69,76,70,2,1,1]);
    v.setUint16(16,1,true);v.setUint16(18,62,true);v.setUint32(20,1,true);v.setBigUint64(40,BigInt(shOffFile),true);
    v.setUint16(52,64,true);v.setUint16(58,64,true);v.setUint16(60,6,true);v.setUint16(62,3,true);
    out.set(o.kode,textOff);out.set(shBytes,shstrOff);out.set(strBytes,strOff);
    syms.forEach((s,i)=>{const p=symOff+(i+1)*24;v.setUint32(p,strOff===0?0:strOff.get?strOff.get(s.nama)??0:strOff,true);});
    // Build symbol table using string offsets.
    syms.forEach((s,i)=>{const p=symOff+(i+1)*24;v.setUint32(p,strOffMap(s.nama),true);out[p+4]=(s.eksternal?0:0x10)|2;v.setUint16(p+6,s.eksternal?0:1,true);v.setBigUint64(p+8,BigInt(s.offset??0),true);v.setBigUint64(p+16,BigInt(s.ukuran??0),true);});
    function strOffMap(n:string):number{return strBytes.indexOf(0,...[])===-1?0:(()=>{let p=1;for(const s of syms){if(s.nama===n)return p;p+=new TextEncoder().encode(s.nama).length+1;}return 0;})();}
    rel.forEach((r,i)=>{const p=relaOff+i*24;const si=symIndex.get(r.simbol)!;const typ=r.tipe==='R_X86_64_64'?1:r.tipe==='R_X86_64_PC32'?2:4;v.setBigUint64(p,BigInt(r.offset),true);v.setBigUint64(p+8,BigInt(si*0x100000000+typ),true);v.setBigInt64(p+16,BigInt(r.addend),true);});
    const sh=(i:number,n:string,t:number,flags:bigint,off:number,size:number,link:number,info:number,a:number,e:number)=>{const p=shOffFile+i*64;v.setUint32(p,shOff.get(n)??0,true);v.setUint32(p+4,t,true);v.setBigUint64(p+8,flags,true);v.setBigUint64(p+24,BigInt(off),true);v.setBigUint64(p+32,BigInt(size),true);v.setUint32(p+40,link,true);v.setUint32(p+44,info,true);v.setBigUint64(p+48,BigInt(a),true);v.setBigUint64(p+56,BigInt(e),true);};
    sh(1,'.text',1,6n,textOff,o.kode.length,0,0,16,0);sh(2,'.rela.text',4,0n,relaOff,relaSize,4,1,8,24);sh(3,'.shstrtab',3,0n,shstrOff,shBytes.length,0,0,1,0);sh(4,'.symtab',2,0n,symOff,symSize,5,1,8,24);sh(5,'.strtab',3,0n,strOff,strBytes.length,0,0,1,0);
    return out;
  }
}
