/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Tahap 4 — Pemeriksaan fondasi biner kernel x86_64.
 * Memeriksa artefak ELF/Multiboot2 yang benar-benar dihasilkan builder,
 * bukan menganggap simulator TypeScript sebagai bukti boot perangkat keras.
 */
import { strict as assert } from 'node:assert';
import { KernelELFBuilder } from '../../src/compiler/targets/kernel/kernel-elf-builder.js';
import { ELF64Validator } from '../../src/compiler/targets/kernel/elf64-validator.js';
import { Multiboot2Validator } from '../../src/compiler/targets/kernel/multiboot2-validator.js';
import { generateKernelLinkerScript } from '../../src/compiler/targets/kernel/kernel-linker-script.js';

let passed=0;
function check(name:string, fn:()=>void):void {
  fn();
  passed++;
  console.log(`[LULUS] ${name}`);
}

const image=new KernelELFBuilder({kernelName:'nusantara-phase4-foundation'}).build();

check('builder menghasilkan artefak biner non-kosong',()=>{
  assert.ok(image instanceof Uint8Array);
  assert.ok(image.byteLength>4096);
});

check('header Multiboot2 valid',()=>{
  const result=Multiboot2Validator.inspect(image);
  assert.equal(result.valid,true,JSON.stringify(result.errors??[]));
});

check('struktur ELF64 valid',()=>{
  const result=ELF64Validator.inspect(image);
  assert.equal(result.valid,true,JSON.stringify(result.errors??[]));
});

const view=new DataView(image.buffer,image.byteOffset,image.byteLength);
check('ELF mengidentifikasi AMD64 little-endian executable',()=>{
  assert.deepEqual(Array.from(image.slice(0,4)),[0x7f,0x45,0x4c,0x46]);
  assert.equal(view.getUint8(4),2,'ELFCLASS64');
  assert.equal(view.getUint8(5),1,'little-endian');
  assert.equal(view.getUint16(16,true),2,'ET_EXEC');
  assert.equal(view.getUint16(18,true),62,'EM_X86_64');
});

const entry=view.getBigUint64(24,true);
const phoff=Number(view.getBigUint64(32,true));
const phentsize=view.getUint16(54,true);
const phnum=view.getUint16(56,true);
const loads:Array<{flags:number;offset:bigint;vaddr:bigint;filesz:bigint;memsz:bigint;align:bigint}>=[];
for(let i=0;i<phnum;i++){
  const p=phoff+i*phentsize;
  if(view.getUint32(p,true)!==1) continue;
  loads.push({
    flags:view.getUint32(p+4,true),
    offset:view.getBigUint64(p+8,true),
    vaddr:view.getBigUint64(p+16,true),
    filesz:view.getBigUint64(p+32,true),
    memsz:view.getBigUint64(p+40,true),
    align:view.getBigUint64(p+48,true),
  });
}

check('ELF memiliki segmen PT_LOAD',()=>{
  assert.ok(phentsize>=56);
  assert.ok(loads.length>=2);
});

check('semua PT_LOAD memenuhi ukuran dan alignment ELF',()=>{
  for(const segment of loads){
    assert.ok(segment.memsz>=segment.filesz);
    if(segment.align>1n){
      assert.equal(segment.offset%segment.align,segment.vaddr%segment.align);
    }
  }
});

check('entry point berada di segmen executable',()=>{
  const executable=loads.some(s=>(s.flags&1)!==0 && entry>=s.vaddr && entry<s.vaddr+s.memsz);
  assert.equal(executable,true,`entry=0x${entry.toString(16)}`);
});

check('segmen tidak menggabungkan izin tulis dan eksekusi',()=>{
  for(const segment of loads) assert.notEqual(segment.flags&3,3,'W^X dilanggar');
});

check('linker script memuat entry dan layout higher-half',()=>{
  const script=generateKernelLinkerScript();
  assert.match(script,/ENTRY\(_start\)/);
  assert.match(script,/KERNEL_PHYS_BASE/);
  assert.match(script,/KERNEL_VIRT_BASE/);
  assert.match(script,/\.text/);
  assert.match(script,/\.rodata/);
  assert.match(script,/\.bss/);
});

console.log(`\nHASIL TAHAP 4: ${passed}/9 pemeriksaan fondasi lulus.`);
