import assert from 'node:assert/strict';
import { AddressSpace, UserRegionType } from '../../src/runtime/os/memory/address-space.js';
import { PagePermissions } from '../../src/runtime/os/memory/types.js';
import { ELF64UserLoader } from '../../src/runtime/os/process/elf-loader.js';
import { UserELFBuilder } from '../../src/compiler/targets/kernel/user-elf-builder.js';

const elf=UserELFBuilder.buildUserTestProgram();
const elfWithBss=new Uint8Array(elf);
const elfView=new DataView(elfWithBss.buffer);
const fileSize=elfView.getBigUint64(96,true);
elfView.setBigUint64(104,fileSize+16n,true);
const space=new AddressSpace();
const written:Array<{address:bigint;bytes:Uint8Array}>=[];
const physicalMemory=new Map<bigint,number>();
const ok=ELF64UserLoader.loadAndPopulate(elfWithBss,space,(address,data)=>{written.push({address,bytes:new Uint8Array(data)});for(let i=0;i<data.length;i++)physicalMemory.set(address+BigInt(i),data[i]);return true;});
assert.equal(ok.success,true,ok.error);
assert.ok(written.length>=2,'Halaman harus di-zero dan segmen file harus disalin.');
assert.ok(space.translate(ok.program!.entryPoint)!==null,'Entry point harus terpetakan.');
assert.ok(space.getAllRegions().some(r=>r.id.startsWith('elf_loaded_seg_')),'Region baru dipublikasikan setelah copy berhasil.');
const bssPhysical=space.translate(ok.program!.entryPoint+fileSize)!;
for(let i=0n;i<16n;i++)assert.equal(physicalMemory.get(bssPhysical+i),0,'BSS harus di-zero sebelum proses dijalankan.');

const failedSpace=new AddressSpace();
const baseline=failedSpace.getMappedPageCount();
let calls=0;
const failed=ELF64UserLoader.loadAndPopulate(elf,failedSpace,()=>{calls++;return calls<2;});
assert.equal(failed.success,false);
assert.equal(failedSpace.getMappedPageCount(),baseline,'Semua mapping transaksi gagal harus di-rollback.');
assert.equal(failedSpace.getAllRegions().length,0,'Tidak boleh ada region yatim setelah rollback.');

const oversized=new Uint8Array(elf);
new DataView(oversized.buffer).setBigUint64(104,64n*1024n*1024n+1n,true);
const tooLarge=ELF64UserLoader.loadAndPopulate(oversized,new AddressSpace(),()=>true);
assert.equal(tooLarge.success,false,'ELF dengan kebutuhan memori berlebihan harus ditolak sebelum alokasi.');

const regionCollisionSpace=new AddressSpace();
regionCollisionSpace.addRegion({id:'elf_loaded_seg_0',type:UserRegionType.DATA,virtualAddress:0x600000n,sizeBytes:4096,permissions:PagePermissions.USER_READ_WRITE,isShared:false,name:'reserved'});
const regionCollision=ELF64UserLoader.loadAndPopulate(elf,regionCollisionSpace,()=>true);
assert.equal(regionCollision.success,false,'ID region yang sudah dipakai harus ditolak.');
assert.equal(regionCollisionSpace.getAllRegions().length,1,'Region yang sudah ada tidak boleh ditimpa.');

const collisionSpace=new AddressSpace();
collisionSpace.mapPage(0x00400000n,0x02000000n,3,true);
const collision=ELF64UserLoader.loadAndPopulate(elf,collisionSpace,()=>true);
assert.equal(collision.success,false,'Target yang telah dipetakan harus ditolak.');
assert.equal(collisionSpace.getMappedPageCount(),3,'Mapping yang telah ada tidak boleh berubah.');
console.log('[LULUS] Phase 624 ELF transactional load/populate/rollback.');
