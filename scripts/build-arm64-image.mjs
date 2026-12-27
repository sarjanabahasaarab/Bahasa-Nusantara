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
 'src/runtime/os/arch/arm64/boot-identity-map.c',
 'src/runtime/os/arch/arm64/boot-page-table-identity.c',
 'src/runtime/os/arch/arm64/boot-identity-sources.c',
 'src/runtime/os/arch/arm64/boot-identity-linker-layout.c',
 'src/runtime/os/arch/arm64/boot-identity-apply.c',
 'src/runtime/os/arch/arm64/boot-identity-framebuffer.c',
 'src/runtime/os/arch/arm64/mmu.c',
 'src/runtime/os/arch/arm64/mmu-activation-preflight.c',
 'src/runtime/os/arch/arm64/page-table-pool.c',
 'src/runtime/os/arch/arm64/page-table-pool-pmm.c',
 'src/runtime/os/arch/arm64/exception-vectors.S',
 'src/runtime/os/arch/arm64/exception-mapping-preflight.c',
 'src/runtime/os/arch/arm64/mmu-transition-preflight.c',
 'src/runtime/os/arch/arm64/boot-transition-handoff.c',
 'src/runtime/os/arch/arm64/mmu-control.c',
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
 'src/runtime/os/arch/arm64/kernel-va-layout.c',
 'src/runtime/os/arch/arm64/framebuffer-window.c',
 'src/runtime/os/arch/arm64/framebuffer-window-layout-bind.c',
 'src/runtime/os/arch/arm64/framebuffer-map.c',
 'src/runtime/os/arch/arm64/framebuffer-window-map.c',
 'src/runtime/os/arch/arm64/framebuffer-boot-plan.c',
 'src/runtime/os/arch/arm64/framebuffer-boot-activate.c',
 'src/runtime/os/arch/arm64/framebuffer-boot-splash.c',
 'src/runtime/os/arch/arm64/framebuffer-native-surface.c',
 'src/runtime/os/arch/arm64/desktop-compositor-native-bridge.c',
 'src/runtime/os/arch/arm64/desktop-compositor-wire-abi-v1.c',
 'src/runtime/os/arch/arm64/desktop-session-v1.c',
 'src/runtime/os/arch/arm64/desktop-shell-v1.c',
 'src/runtime/os/arch/arm64/desktop-text-renderer-v1.c',
 'src/runtime/os/arch/arm64/desktop-shell-scene-v1.c',
 'src/runtime/os/arch/arm64/desktop-window-renderer-v1.c',
 'src/runtime/os/arch/arm64/file-manager-grid-v1.c',
 'src/runtime/os/arch/arm64/file-manager-grid-view-v1.c',
 'src/runtime/os/arch/arm64/file-manager-scroll-v1.c',
 'src/runtime/os/arch/arm64/file-manager-scroll-renderer-v1.c',
 'src/runtime/os/arch/arm64/file-manager-compositor-v1.c',
 'src/runtime/os/arch/arm64/desktop-window-manager-v1.c',
 'src/runtime/os/arch/arm64/desktop-pointer-controller-v1.c',
 'src/runtime/os/arch/arm64/desktop-keyboard-controller-v1.c',
 'src/runtime/os/arch/arm64/desktop-input-router-v1.c',
 'src/runtime/os/arch/arm64/desktop-runtime-v1.c',
 'src/runtime/os/arch/arm64/desktop-runtime-renderer-v1.c',
 'src/runtime/os/arch/arm64/desktop-event-pump-v1.c',
 'src/runtime/os/arch/arm64/memory-map.c',
 'src/runtime/os/arch/arm64/fdt-pmm-bootstrap.c',
 'src/runtime/os/arch/arm64/arm64-pmm-guard.c',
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
for(const symbol of ['_start','nusantara_arm64_secondary_entry','nusantara_arm64_secondary_bootstrap','nusantara_arm64_psci_cpu_on','nusantara_arm64_desktop_session_open_v1','nusantara_arm64_desktop_session_submit_v1','nusantara_arm64_desktop_shell_render_v1','nusantara_arm64_desktop_window_renderer_render_v1','nusantara_arm64_file_manager_scene_build_v1','nusantara_arm64_file_manager_compositor_append_v1','nusantara_arm64_desktop_runtime_renderer_callback_v1','nusantara_arm64_desktop_event_pump_run_once_v1','nusantara_arm64_framebuffer_boot_splash_draw_frame',
 'arm64_exception_vectors','nusantara_arm64_install_exception_vectors',
 'nusantara_arm64_mmu_enable_el1','nusantara_arm64_mmu_is_enabled',
 'nusantara_arm64_boot_identity_plan_append_framebuffer','nusantara_arm64_boot_transition_handoff_prepare',
 'nusantara_arm64_kernel_va_layout_init','nusantara_arm64_framebuffer_boot_plan_prepare',
 'nusantara_arm64_framebuffer_boot_splash_activate',
 'nusantara_arm64_pmm_guard_init']) {
 if(!symbols.stdout.split(/\r?\n/).some(line=>line.trim().endsWith(' '+symbol)))
  throw new Error('Simbol wajib tidak tertaut ke Image: '+symbol);
}
const symbolTable=new Map();
for(const line of symbols.stdout.split(/\r?\n/)){
 const parts=line.trim().split(/\s+/);
 if(parts.length>=3 && /^[0-9a-fA-F]+$/.test(parts[0]))
  symbolTable.set(parts[parts.length-1],BigInt('0x'+parts[0]));
}
for(const symbol of ['_image_start','_image_end','_text_start','_text_end',
 '_rodata_start','_rodata_end','_data_start','_data_end',
 '_stack_start','_stack_end','_bss_start','_bss_end',
 'arm64_stack_bottom','arm64_stack_top',
 'nusantara_arm64_boot_main']){
 if(!symbolTable.has(symbol))throw new Error('Simbol boot/linker wajib tidak ditemukan: '+symbol);
}
const imageStart=symbolTable.get('_image_start');
const imageEnd=symbolTable.get('_image_end');
const textStart=symbolTable.get('_text_start');
const textEnd=symbolTable.get('_text_end');
const rodataStart=symbolTable.get('_rodata_start');
const rodataEnd=symbolTable.get('_rodata_end');
const dataStart=symbolTable.get('_data_start');
const dataEnd=symbolTable.get('_data_end');
const stackRegionStart=symbolTable.get('_stack_start');
const stackRegionEnd=symbolTable.get('_stack_end');
const bssStart=symbolTable.get('_bss_start');
const bssEnd=symbolTable.get('_bss_end');
const stackBottom=symbolTable.get('arm64_stack_bottom');
const stackTop=symbolTable.get('arm64_stack_top');
if((imageStart&4095n)!==0n || (imageEnd&4095n)!==0n || imageEnd<=imageStart)
 throw new Error('Rentang image ARM64 tidak valid atau tidak sejajar halaman 4 KiB');
const pageAligned=value=>(value&4095n)===0n;
const regions=[
 ['text',textStart,textEnd],
 ['rodata',rodataStart,rodataEnd],
 ['data',dataStart,dataEnd],
 ['stack',stackRegionStart,stackRegionEnd],
 ['BSS',bssStart,bssEnd]
];
let previousEnd=imageStart;
for(const [name,start,end] of regions){
 if(!pageAligned(start)||!pageAligned(end)||start<previousEnd||end<start||end>imageEnd)
  throw new Error(`Rentang ${name} tidak sejajar halaman, tumpang tindih, atau di luar image`);
 previousEnd=end;
}
if(textStart!==imageStart || previousEnd>imageEnd)
 throw new Error('Urutan rentang linker ARM64 tidak konsisten');
if((stackBottom&15n)!==0n || (stackTop&15n)!==0n ||
   stackBottom<stackRegionStart || stackTop>stackRegionEnd ||
   stackTop-stackBottom!==16384n || stackRegionEnd-stackRegionStart!==16384n)
 throw new Error('Stack aktif ARM64 tidak valid: harus 16 KiB, sejajar 16 byte, dan berada di dalam image');
console.log('Validasi linker: text, rodata, data, dan BSS memiliki batas halaman 4 KiB terpisah tanpa tumpang tindih.');
console.log('Validasi linker: stack aktif 16 KiB memiliki wilayah halaman tersendiri, terpisah dari BSS.');
console.log('Simbol boot utama, secondary trampoline, bootstrap, PSCI, native desktop session, dan renderer animasi boot tertaut.');
run('llvm-objcopy',['-O','binary',elf,output]);
run('llvm-readelf',['-h',elf]);
console.log(`ARM64 Image dengan framebuffer FDT → PMM boot integration: ${output}`);
