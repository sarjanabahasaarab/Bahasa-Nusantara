#!/usr/bin/env node
/**
 * Phase 528: link freestanding x86_64 modules and call the PCI probe from Ring 0.
 * The probe is BSP-only at this stage; full SMP driver activation is a later phase.
 */
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { KernelELFBuilder } from '../src/compiler/targets/kernel/kernel-elf-builder.js';
import { Multiboot2HeaderBuilder } from '../src/compiler/targets/kernel/boot-headers.js';
import { X86BootstrapEncoder } from '../src/compiler/targets/kernel/x86-bootstrap-encoder.js';

function run(command: string, args: string[]): void {
  execFileSync(command, args, { stdio: 'inherit' });
}

function sha256(bytes: Uint8Array): string {
  return createHash('sha256').update(bytes).digest('hex');
}

const outputPath = resolve(process.argv[2] ?? 'bin/nusantara-kernel.elf');
const root = process.cwd();
const pciSource = join(root, 'src/runtime/os/arch/x86_64/pci-config.c');
const pciHeader = join(root, 'src/runtime/os/arch/x86_64/pci-config.h');
const contractSource = join(root, 'src/runtime/os/arch/x86_64/kernel-native-contract.c');
const pciProbeSource = join(root, 'src/runtime/os/arch/x86_64/pci-enumeration-boot.c');
for (const file of [pciSource, pciHeader, contractSource, pciProbeSource]) {
  if (!existsSync(file)) throw new Error(`Phase 528 source missing: ${file}`);
}

const temp = mkdtempSync(join(tmpdir(), 'nusantara-phase528-'));
try {
  const pciObject = join(temp, 'pci-config.o');
  const contractObject = join(temp, 'kernel-native-contract.o');
  const pciProbeObject = join(temp, 'pci-enumeration-boot.o');
  const nativeElf = join(temp, 'native-modules.elf');
  const nativeBinary = join(temp, 'native-modules.bin');
  const linkerScript = join(temp, 'native-modules.ld');

  const commonFlags = [
    '--target=x86_64-unknown-none-elf', '-std=c11', '-O2',
    '-ffreestanding', '-fno-builtin', '-fno-stack-protector',
    '-fno-pic', '-fno-pie', '-fno-asynchronous-unwind-tables',
    '-fno-unwind-tables', '-ffunction-sections', '-fdata-sections', '-mno-red-zone',
    '-mcmodel=small', '-mno-mmx', '-mno-sse', '-mno-sse2',
    '-Wall', '-Wextra', '-Werror', '-c',
  ];
  run('clang', [...commonFlags, pciSource, '-o', pciObject]);
  run('clang', [...commonFlags, contractSource, '-o', contractObject]);
  run('clang', [...commonFlags, pciProbeSource, '-o', pciProbeObject]);

  const multiboot = new Multiboot2HeaderBuilder().addMemoryMapRequestTag(true).build();
  const textOffset = 0x1000 + Math.ceil(multiboot.byteLength / 16) * 16;
  const textPhysicalAddress = 0x0010_0000 + (textOffset - 0x1000);
  // The callback instruction has a fixed size; a dummy address gives the final bootstrap length.
  const bootstrap = X86BootstrapEncoder.generateBootstrapBinary({
    loadAddress: textPhysicalAddress,
    nativeEntryPoint: 0n,
  }).codeBytes;
  const nativeAlignmentPadding = (16 - (bootstrap.byteLength % 16)) % 16;
  const nativePhysicalAddress = textPhysicalAddress + bootstrap.byteLength + nativeAlignmentPadding;

  const linker = `OUTPUT_FORMAT(elf64-x86-64)
ENTRY(nusantara_kernel_native_pci_probe)
SECTIONS
{
  . = 0x${nativePhysicalAddress.toString(16)};
  .text : ALIGN(16) { KEEP(*(.text.nusantara_kernel_native_pci_probe)) *(.text .text.*) }
  .rodata : ALIGN(16) { *(.rodata .rodata.*) }
  .data : ALIGN(16) { *(.data .data.*) *(.data.rel.ro .data.rel.ro.*) }
  .bss : ALIGN(16) { *(.bss .bss.*) *(COMMON) }
  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
`;
  writeFileSync(linkerScript, linker);
  run('ld.lld', ['-m', 'elf_x86_64', '-T', linkerScript, pciProbeObject, pciObject, contractObject, '-o', nativeElf]);
  const symbols = execFileSync('llvm-readelf', ['-s', nativeElf], { encoding: 'utf8' });
  for (const symbol of ['nusantara_kernel_native_pci_probe', 'nus_pci_cf8cfc_init', 'nus_pci_cf8cfc_read32', 'nus_x86_64_in32', 'nus_x86_64_out32', 'nusantara_kernel_native_contract']) {
    if (!symbols.includes(symbol)) throw new Error('Phase 528 native symbol missing: ' + symbol);
  }
  run('llvm-objcopy', ['-O', 'binary', '--only-section=.text', '--only-section=.rodata', '--only-section=.data', nativeElf, nativeBinary]);

  const nativeSymbols = execFileSync('llvm-nm', ['-n', nativeElf], { encoding: 'utf8' });
  const entryMatch = nativeSymbols.match(/^([0-9a-fA-F]+)\s+[Tt]\s+nusantara_kernel_native_pci_probe$/m);
  if (!entryMatch) throw new Error('Phase 528 native PCI probe entry symbol is missing');
  const nativeEntryPoint = BigInt('0x' + entryMatch[1]);
  if (nativeEntryPoint !== BigInt(nativePhysicalAddress)) throw new Error('Native PCI probe is not located at the start of the appended payload');
  const nativePayload = new Uint8Array(readFileSync(nativeBinary));
  if (nativePayload.byteLength === 0) throw new Error('Phase 528 native payload is empty');
  const kernelBytes = new KernelELFBuilder({
    kernelName: 'nusantara-os-kernel',
    nativePayload,
    nativeEntryPoint,
  }).build();

  mkdirSync(dirname(outputPath), { recursive: true });
  writeFileSync(outputPath, kernelBytes);
  const manifest = {
    phase: 528,
    architecture: 'x86_64',
    format: 'ELF64',
    nativePayloadIncludedInExecutableLoadSegment: true,
    nativePayloadExecutedByBootstrap: true,
    nativePciProbeExecutedBeforeBootSentinel: true,
    nativeEntryPoint: '0x' + nativeEntryPoint.toString(16),
    nativePhysicalAddress: `0x${nativePhysicalAddress.toString(16)}`,
    textFileOffset: textOffset,
    nativePayloadFileOffset: textOffset + bootstrap.byteLength + nativeAlignmentPadding,
    bootstrapBytes: bootstrap.byteLength,
    nativeAlignmentPaddingBytes: nativeAlignmentPadding,
    nativePayloadBytes: nativePayload.byteLength,
    nativePayloadSha256: sha256(nativePayload),
    kernelBytes: kernelBytes.byteLength,
    kernelSha256: sha256(kernelBytes),
    modules: ['pci-config.c', 'kernel-native-contract.c', 'pci-enumeration-boot.c'],
  };
  writeFileSync(`${outputPath}.native.json`, JSON.stringify(manifest, null, 2) + '\n');
  console.log('[LULUS] Phase 528 native PCI probe tertaut dan dipanggil oleh bootstrap Ring 0.');
  console.log(JSON.stringify(manifest, null, 2));
} finally {
  rmSync(temp, { recursive: true, force: true });
}
