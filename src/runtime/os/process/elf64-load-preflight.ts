/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Phase 623 — preflight ELF64 x86-64 untuk pemuatan userland.
 * Modul murni: tidak memetakan halaman dan tidak mengubah AddressSpace.
 */
export interface SegmenRencanaELF64 {
 readonly indeks:number; readonly offsetBerkas:bigint; readonly alamatVirtual:bigint;
 readonly ukuranBerkas:bigint; readonly ukuranMemori:bigint; readonly alignment:bigint;
 readonly flags:number; readonly alamatAkhir:bigint;
}
export interface RencanaMuatELF64 {
 readonly entryPoint:bigint; readonly segmen:readonly SegmenRencanaELF64[];
 readonly totalMemori:bigint;
}
export type KodeGalatELF64 =
 | 'BERKAS_TERPOTONG'|'MAGIC_TIDAK_VALID'|'FORMAT_TIDAK_DIDUKUNG'|'ARSITEKTUR_TIDAK_DIDUKUNG'
 | 'HEADER_TIDAK_VALID'|'TABEL_PROGRAM_DI_LUAR_BERKAS'|'SEGMEN_TIDAK_VALID'
 | 'SEGMEN_TUMPANG_TINDIH'|'ENTRY_BUKAN_KODE'|'TANPA_SEGMEN_MUAT';
export interface HasilPreflightELF64 { readonly valid:boolean; readonly rencana?:RencanaMuatELF64; readonly kodeGalat?:KodeGalatELF64; readonly pesan?:string; }
const MIN_USER=0x0000_0000_0001_0000n;
const MAX_USER=0x0000_7fff_ffff_ffffn;
const PT_LOAD=1, PT_DYNAMIC=2, PT_INTERP=3, PF_X=1, PF_W=2, PF_R=4;
function gagal(kodeGalat:KodeGalatELF64,pesan:string):HasilPreflightELF64{return Object.freeze({valid:false,kodeGalat,pesan});}
function pangkatDua(v:bigint):boolean{return v>0n&&(v&(v-1n))===0n;}
/** Memvalidasi seluruh header dan segmen sebelum caller melakukan alokasi/mapping. */
export function rencanakanPemuatanELF64(bytes:Uint8Array):HasilPreflightELF64 {
 if(!(bytes instanceof Uint8Array)||bytes.length<64)return gagal('BERKAS_TERPOTONG','Header ELF64 tidak lengkap.');
 const v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
 if(v.getUint32(0,true)!==0x464c457f)return gagal('MAGIC_TIDAK_VALID','Magic ELF tidak cocok.');
 if(bytes[4]!==2||bytes[5]!==1||bytes[6]!==1)return gagal('FORMAT_TIDAK_DIDUKUNG','Hanya ELF64 little-endian versi 1 yang didukung.');
 if(v.getUint16(16,true)!==2)return gagal('FORMAT_TIDAK_DIDUKUNG','Preflight hanya menerima ELF ET_EXEC; ET_DYN memerlukan relokasi/ASLR.');
 if(v.getUint16(18,true)!==0x3e)return gagal('ARSITEKTUR_TIDAK_DIDUKUNG','ELF bukan x86-64.');
 if(v.getUint32(20,true)!==1||v.getUint16(52,true)!==64||v.getUint16(54,true)!==56)return gagal('HEADER_TIDAK_VALID','Versi atau ukuran header ELF/program header tidak valid.');
 const entry=v.getBigUint64(24,true),phoff=v.getBigUint64(32,true),phnum=v.getUint16(56,true);
 if(phnum===0)return gagal('TANPA_SEGMEN_MUAT','ELF tidak memiliki program header.');
 const tableBytes=BigInt(phnum)*56n;
 if(phoff>BigInt(bytes.length)||tableBytes>BigInt(bytes.length)-phoff)return gagal('TABEL_PROGRAM_DI_LUAR_BERKAS','Tabel program header melewati akhir berkas.');
 const segments:SegmenRencanaELF64[]=[];let total=0n,entryExecutable=false;
 for(let i=0;i<phnum;i++){
  const o=Number(phoff+BigInt(i)*56n),type=v.getUint32(o,true);
  if(type===PT_DYNAMIC||type===PT_INTERP)return gagal('FORMAT_TIDAK_DIDUKUNG','ELF dinamis/interpreter belum didukung; hanya executable statis yang diterima.');
  if(type!==PT_LOAD)continue;
  const flags=v.getUint32(o+4,true),offset=v.getBigUint64(o+8,true),address=v.getBigUint64(o+16,true);
  const fileSize=v.getBigUint64(o+32,true),memorySize=v.getBigUint64(o+40,true),alignment=v.getBigUint64(o+48,true);
  if(memorySize===0n||fileSize>memorySize||(flags&~(PF_R|PF_W|PF_X))!==0||
    ((flags&PF_W)!==0&&(flags&PF_X)!==0))return gagal('SEGMEN_TIDAK_VALID',`Flag/ukuran segmen #${i} tidak aman.`);
  if(address<MIN_USER||address>MAX_USER||memorySize>MAX_USER-address)return gagal('SEGMEN_TIDAK_VALID',`Rentang alamat segmen #${i} di luar userland.`);
  if(offset>BigInt(bytes.length)||fileSize>BigInt(bytes.length)-offset)return gagal('SEGMEN_TIDAK_VALID',`Data segmen #${i} di luar berkas.`);
  if(alignment>1n&&(!pangkatDua(alignment)||(address%alignment)!==(offset%alignment)))return gagal('SEGMEN_TIDAK_VALID',`Alignment segmen #${i} tidak valid.`);
  const end=address+memorySize;
  for(const prior of segments){if(address<prior.alamatAkhir&&prior.alamatVirtual<end)return gagal('SEGMEN_TUMPANG_TINDIH',`Segmen #${i} bertumpang tindih dengan #${prior.indeks}.`);}
  if((flags&PF_X)!==0&&entry>=address&&entry<end)entryExecutable=true;
  segments.push(Object.freeze({indeks:i,offsetBerkas:offset,alamatVirtual:address,ukuranBerkas:fileSize,ukuranMemori:memorySize,alignment,flags,alamatAkhir:end}));
  total+=memorySize;
 }
 if(segments.length===0)return gagal('TANPA_SEGMEN_MUAT','Tidak ada segmen PT_LOAD.');
 if(!entryExecutable)return gagal('ENTRY_BUKAN_KODE','Entry point tidak berada di dalam segmen executable.');
 return Object.freeze({valid:true,rencana:Object.freeze({entryPoint:entry,segmen:Object.freeze(segments),totalMemori:total})});
}
