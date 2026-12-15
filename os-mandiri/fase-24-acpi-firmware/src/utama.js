import {buatAcpiFirmware} from './acpi-firmware.js';
import {buatEcamDariMcfg} from '../../fase-23-pci-hardware-access/src/pci-access.js';
function checksum(b,index,length=b.length){b[index]=0;let s=b.subarray(0,length).reduce((a,v)=>(a+v)&255,0);b[index]=(-s)&255;return b;}
function tabel(sig,payload){const b=new Uint8Array(36+payload.length);for(let i=0;i<4;i++)b[i]=sig.charCodeAt(i);new DataView(b.buffer).setUint32(4,b.length,true);b[8]=1;b.set(payload,36);return checksum(b,9);}
function rsdp(addr){const b=new Uint8Array(36);b.set([...Buffer.from('RSD PTR ')]);b.set([...Buffer.from('NUSANT')],9);b[15]=2;const v=new DataView(b.buffer);v.setUint32(20,36,true);v.setBigUint64(24,BigInt(addr),true);checksum(b,8,20);checksum(b,32,36);return b;}
const mcfgPayload=new Uint8Array(24),mv=new DataView(mcfgPayload.buffer);mv.setBigUint64(8,0xe0000000n,true);mv.setUint16(16,0,true);mcfgPayload[18]=0;mcfgPayload[19]=255;
const mcfg=tabel('MCFG',mcfgPayload),rootPayload=new Uint8Array(8);new DataView(rootPayload.buffer).setBigUint64(0,0x3000n,true);const root=tabel('XSDT',rootPayload);
const ruang=new Map([[0x1000n,rsdp(0x2000)],[0x2000n,root],[0x3000n,mcfg]]);
const bacaMemori=async(a,n)=>{const b=ruang.get(BigInt(a));if(!b)throw new Error('Alamat firmware simulasi tidak ditemukan.');return b.slice(0,n);};
const acpi=buatAcpiFirmware({bacaMemori,kandidatRsdp:[0x1000n]});
const hasil=await acpi.inisialisasi();
const ecam=hasil.valid?hasil.mcfg.map(entri=>buatEcamDariMcfg({entri,bacaMemori32:()=>0xffffffff})): [];
const valid=hasil.valid&&hasil.mcfg.length===1&&ecam.every(x=>x.valid);
console.log(JSON.stringify({produk:'NUSANTARA OS',fase:24,status:valid?'VALID':'TIDAK_VALID',firmware:hasil.valid?{root:hasil.root.root,jumlahTabel:hasil.root.jumlahTabel,mcfg:hasil.mcfg.map(x=>({basis:'0x'+x.basis.toString(16),segmen:x.segmen,busAwal:x.busAwal,busAkhir:x.busAkhir}))}:hasil.errors,integrasiPhase23:ecam.map(x=>x.valid?'BACKEND_ECAM_TERBENTUK':x.errors),catatan:'Demonstrasi menggunakan snapshot ACPI simulasi. Pemindaian firmware dan akses MMIO fisik belum dijalankan.'},null,2));
if(!valid)process.exitCode=1;
