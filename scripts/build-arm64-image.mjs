#!/usr/bin/env node
/* SPDX-License-Identifier: Apache-2.0 — Phase 156 framebuffer-aware boot build. */
import { mkdirSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { spawnSync } from 'node:child_process';
const root=process.cwd();
const output=resolve(process.argv[2]??'/tmp/nusantara-arm64/Image');
const work='/tmp/nusantara-arm64-build';
const sources=[
 'src/runtime/os/arch/arm64/image.S',
 'src/runtime/os/arch/arm64/secondary-entry.S',
 'src/runtime/os/arch/arm64/boot-main.c',
 'src/runtime/os/arch/arm64/secondary-boot.c',
 'src/runtime/os/arch/arm64/percpu.c',
 'src/runtime/os/arch/arm64/psci.c',
 'src/runtime/os/arch/arm64/fdt-header.c',
 'src/runtime/os/arch/arm64/fdt-memory.c',
 'src/runtime/os/arch/arm64/fdt-framebuffer.c',
 'src/runtime/os/arch/arm64/fdt-simple-framebuffer.c',
 'src/runtime/os/arch/arm64/framebuffer-reservation.c',
 'src/runtime/os/arch/arm64/framebuffer-pmm.c',
 'src/runtime/os/arch/arm64/framebuffer-boot-handoff.c',
 'src/runtime/os/arch/arm64/framebuffer-boot-splash.c',
 'src/runtime/os/arch/arm64/framebuffer-native-surface.c',
 'src/runtime/os/arch/arm64/desktop-compositor-native-bridge.c',
 'src/runtime/os/arch/arm64/desktop-compositor-wire-abi-v1.c',
 'src/runtime/os/arch/arm64/desktop-session-v1.c',
 'src/runtime/os/arch/arm64/memory-map.c',
 'src/runtime/os/arch/arm64/fdt-pmm-bootstrap.c',
 'src/runtime/os/arch/arm64/boot-memory.c',
 'src/runtime/os/arch/arm64/freestanding/memory.c',
 'src/runtime/os/memory/physical-frame-allocator.c'
];
function run(cmd,args){
 const r=spawnSync(cmd,args,{cwd:root,encoding:'utf8'});
 if(r.stdout)process.stdout.write(r.stdout);
 if(r.stderr)process.stderr.write(r.stderr);
 if(r.error)throw r.error;
 if(r.status!==0)throw new Error(`Gagal (${r.status}): ${cmd} ${args.join(' ')}`);
}
mkdirSync(dirname(output),{recursive:true});mkdirSync(work,{recursive:true});
const objects=[];
for(let i=0;i<sources.length;i++){
 const obj=resolve(work,`object-${i}.o`);
 run('clang',['--target=aarch64-none-elf','-mcpu=cortex-a57','-std=c11',
  '-ffreestanding','-fno-builtin','-fno-stack-protector','-fno-pic',
  '-mgeneral-regs-only','-Wall','-Wextra','-Werror',
  '-Isrc/runtime/os/arch/arm64','-Isrc/runtime/os/memory',
  '-c',resolve(root,sources[i]),'-o',obj]);
 objects.push(obj);
}
const elf=resolve(work,'nusantara-arm64.elf');
run('ld.lld',['-m','aarch64elf','-nostdlib','--no-undefined',
 '-T',resolve(root,'src/runtime/os/arch/arm64/image.ld'),'-o',elf,...objects]);
const symbols=spawnSync('llvm-nm',['-g',elf],{cwd:root,encoding:'utf8'});
if(symbols.error)throw symbols.error;
if(symbols.status!==0)throw new Error('Gagal memeriksa simbol kernel ARM64');
for(const symbol of ['_start','nusantara_arm64_secondary_entry','nusantara_arm64_secondary_bootstrap','nusantara_arm64_psci_cpu_on','nusantara_arm64_desktop_session_open_v1','nusantara_arm64_desktop_session_submit_v1','nusantara_arm64_framebuffer_boot_splash_draw_frame']) {
 if(!symbols.stdout.split(/\r?\n/).some(line=>line.trim().endsWith(' '+symbol)))
  throw new Error('Simbol wajib tidak tertaut ke Image: '+symbol);
}
console.log('Simbol boot utama, secondary trampoline, bootstrap, PSCI, native desktop session, dan renderer animasi boot tertaut.');
run('llvm-objcopy',['-O','binary',elf,output]);
run('llvm-readelf',['-h',elf]);
console.log(`ARM64 Image dengan framebuffer FDT → PMM boot integration: ${output}`);
