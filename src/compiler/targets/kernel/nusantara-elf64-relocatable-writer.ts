export type TipeRelokasiX64='R_X86_64_64'|'R_X86_64_PC32'|'R_X86_64_PLT32';
export interface SimbolObjekX64 {readonly nama:string;readonly offset?:number;readonly ukuran?:number;readonly eksternal?:boolean;}
export interface RelokasiObjekX64 {readonly offset:number;readonly simbol:string;readonly tipe:TipeRelokasiX64;readonly addend:number;}
export interface OpsiELF64Relokasi {readonly namaFungsi:string;readonly kode:Uint8Array;readonly simbolTambahan?:readonly SimbolObjekX64[];readonly relokasi?:readonly RelokasiObjekX64[];}
const align=(n:number,a:number)=>Math.ceil(n/a)*a;
export class PenulisObjekELF64Relokasi {
 public tulis(o:OpsiELF64Relokasi):Uint8Array {
  if(!/^[A-Za-z_.$][A-Za-z0-9_.$]*$/u.test(o.namaFungsi)||!(o.kode instanceof Uint8Array)||o.kode.length===0)throw new Error('Fungsi atau kode objek tidak valid.');
  const syms:SimbolObjekX64[]=[{nama:o.namaFungsi,offset:0,ukuran:o.kode.length},...(o.simbolTambahan??[])];
  if(new Set(syms.map(s=>s.nama)).size!==syms.length||syms.some(s=>!/^[A-Za-z_.$][A-Za-z0-9_.$]*$/u.test(s.nama)))throw new Error('Nama simbol duplikat atau tidak valid.');
  const rel=o.relokasi??[],indices=new Map(syms.map((s,i)=>[s.nama,i+1]));
  for(const r of rel)if(!Number.isSafeInteger(r.offset)||r.offset<0||r.offset+(r.tipe==='R_X86_64_64'?8:4)>o.kode.length||!indices.has(r.simbol))throw new Error('Relokasi tidak valid.');
  const str=[0],strIndex=new Map<string,number>();for(const s of syms){strIndex.set(s.nama,str.length);str.push(...new TextEncoder().encode(s.nama),0);}
  const sectionNames=['','.text','.rela.text','.shstrtab','.symtab','.strtab'],shstr=[0],shIndex=new Map<string,number>();for(const n of sectionNames.slice(1)){shIndex.set(n,shstr.length);shstr.push(...new TextEncoder().encode(n),0);}
  const textOff=64,relaOff=align(textOff+o.kode.length,8),shstrOff=relaOff+rel.length*24,symOff=align(shstrOff+shstr.length,8),symSize=(syms.length+1)*24,strOff=symOff+symSize,shOff=align(strOff+str.length,8),total=shOff+6*64;
  if(!Number.isSafeInteger(total))throw new RangeError('Objek ELF terlalu besar.');
  const out=new Uint8Array(total),v=new DataView(out.buffer);out.set([127,69,76,70,2,1,1]);v.setUint16(16,1,true);v.setUint16(18,62,true);v.setUint32(20,1,true);v.setBigUint64(40,BigInt(shOff),true);v.setUint16(52,64,true);v.setUint16(58,64,true);v.setUint16(60,6,true);v.setUint16(62,3,true);
  out.set(o.kode,textOff);out.set(shstr,shstrOff);out.set(str,strOff);
  syms.forEach((s,i)=>{const p=symOff+(i+1)*24;v.setUint32(p,strIndex.get(s.nama)!,true);out[p+4]=s.eksternal?0x10:0x12;v.setUint16(p+6,s.eksternal?0:1,true);v.setBigUint64(p+8,BigInt(s.offset??0),true);v.setBigUint64(p+16,BigInt(s.ukuran??0),true);});
  rel.forEach((r,i)=>{const p=relaOff+i*24,t=r.tipe==='R_X86_64_64'?1:r.tipe==='R_X86_64_PC32'?2:4;v.setBigUint64(p,BigInt(r.offset),true);v.setBigUint64(p+8,BigInt(indices.get(r.simbol)!)*0x100000000n+BigInt(t),true);v.setBigInt64(p+16,BigInt(r.addend),true);});
  const section=(i:number,n:string,t:number,f:bigint,off:number,size:number,link:number,info:number,a:number,e:number)=>{const p=shOff+i*64;v.setUint32(p,shIndex.get(n)??0,true);v.setUint32(p+4,t,true);v.setBigUint64(p+8,f,true);v.setBigUint64(p+24,BigInt(off),true);v.setBigUint64(p+32,BigInt(size),true);v.setUint32(p+40,link,true);v.setUint32(p+44,info,true);v.setBigUint64(p+48,BigInt(a),true);v.setBigUint64(p+56,BigInt(e),true);};
  section(1,'.text',1,6n,textOff,o.kode.length,0,0,16,0);section(2,'.rela.text',4,0n,relaOff,rel.length*24,4,1,8,24);section(3,'.shstrtab',3,0n,shstrOff,shstr.length,0,0,1,0);section(4,'.symtab',2,0n,symOff,symSize,5,1,8,24);section(5,'.strtab',3,0n,strOff,str.length,0,0,1,0);
  return out;
 }
}
