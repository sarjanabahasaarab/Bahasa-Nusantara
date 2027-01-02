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
const virtioPciSource = join(root, 'src/runtime/os/arch/x86_64/virtio-pci.c');
const virtioBlkDiscoverySource = join(root, 'src/runtime/os/arch/x86_64/virtio-block-pci-discovery.c');
const virtioBlkResourcesSource = join(root, 'src/runtime/os/arch/x86_64/virtio-block-pci-resources.c');
const freestandingMemorySource = join(root, 'src/runtime/os/arch/x86_64/freestanding-memory.c');
const bootstrapDmaSource = join(root, 'src/runtime/os/arch/x86_64/bootstrap-dma-buffer.c');
const bootstrapDmaProbeSource = join(root, 'src/runtime/os/arch/x86_64/bootstrap-dma-runtime-probe.c');
const dmaBufferSource = join(root, 'src/runtime/os/arch/x86_64/dma-buffer.c');
const dmaSyncSource = join(root, 'src/runtime/os/arch/x86_64/dma-sync.c');
const dmaSyncNativeSource = join(root, 'src/runtime/os/arch/x86_64/dma-sync-native.c');
const bootstrapPmmSource = join(root, 'src/runtime/os/arch/x86_64/x86-bootstrap-pmm-page-table.c');
const bootstrapDirectMapSource = join(root, 'src/runtime/os/arch/x86_64/x86-bootstrap-direct-map.c');
const bootstrapPmmProbeSource = join(root, 'src/runtime/os/arch/x86_64/bootstrap-pmm-runtime-probe.c');
const pageTableSource = join(root, 'src/runtime/os/arch/x86_64/x86-page-table.c');
const physicalFrameAllocatorSource = join(root, 'src/runtime/os/memory/physical-frame-allocator.c');
const kernelStackPmmSource = join(root, 'src/runtime/os/arch/x86_64/kernel-stack-pmm.c');
const rootDeviceSource = join(root, 'src/runtime/os/components/09-multiboot2-root-device.c');
const initramfsParserSource = join(root, 'src/runtime/os/components/09-initramfs-newc.c');
const moduleCatalogSource = join(root, 'src/runtime/os/components/09-multiboot2-module.c');
const pmmRangeReservationSource = join(root, 'src/runtime/os/components/09-pmm-range-reservation.c');
const initramfsBootSource = join(root, 'src/runtime/os/arch/x86_64/initramfs-native-boot.c');
const initramfsRofsSource = join(root, 'src/runtime/os/components/09-initramfs-rofs.c');
const systemSeedContractSource = join(root, 'src/runtime/os/components/09-system-seed-contract.c');
const nativeElf64LoaderSource = join(root, 'src/runtime/os/arch/x86_64/native-elf64-loader.c');
const nativeElf64PmmBackendSource = join(root, 'src/runtime/os/arch/x86_64/native-elf64-pmm-backend.c');
const nativeUserStackSource = join(root, 'src/runtime/os/arch/x86_64/native-user-stack.c');
const nativeProcessStackAbiSource = join(root, 'src/runtime/os/arch/x86_64/native-process-stack-abi.c');
const nativeProcessImageSource = join(root, 'src/runtime/os/arch/x86_64/native-process-image.c');
const nativeUserEntrySource = join(root, 'src/runtime/os/arch/x86_64/native-user-entry.c');
const ring3LaunchPreflightSource = join(root, 'src/runtime/os/arch/x86_64/ring3-launch-preflight.c');
const nativeGdtTssSource = join(root, 'src/runtime/os/arch/x86_64/native-gdt-tss.c');
const nativeSchedulerDispatchSource = join(root, 'src/runtime/os/arch/x86_64/native-scheduler-dispatch.c');
const nativeTssSchedulerHandoffSource = join(root, 'src/runtime/os/arch/x86_64/native-tss-scheduler-handoff.c');
const nativeContextSwitchSource = join(root, 'src/runtime/os/arch/x86_64/native-context-switch.S');
const nativeSyscallCpuLocalSource = join(root, 'src/runtime/os/arch/x86_64/native-syscall-cpu-local.c');
const processRuntimeSource = join(root, 'src/runtime/os/process/process.c');
const schedulerRuntimeSource = join(root, 'src/runtime/os/scheduler/scheduler.c');
const nativeSyscallProcessContextSource = join(root, 'src/runtime/os/arch/x86_64/native-syscall-process-context.c');
const nativeUserPageValidationSource = join(root, 'src/runtime/os/arch/x86_64/native-user-page-validation.c');
const nativePagedUserCopySource = join(root, 'src/runtime/os/arch/x86_64/native-paged-user-copy.c');
const nativeUserCopyFixupSource = join(root, 'src/runtime/os/arch/x86_64/native-user-copy-fixup.c');
const nativeUserCopyAsmSource = join(root, 'src/runtime/os/arch/x86_64/native-user-copy-asm.c');
const nativePagedUserCopyAsmAdapterSource = join(root, 'src/runtime/os/arch/x86_64/native-paged-user-copy-asm-adapter.c');
const nativeUserCopyAsmStubSource = join(root, 'src/runtime/os/arch/x86_64/native-user-copy-asm.S');
const nativeExceptionDispatcherSource = join(root, 'src/runtime/os/arch/x86_64/native-exception-dispatcher.c');
const nativeExceptionBridgeSource = join(root, 'src/runtime/os/arch/x86_64/native-exception-bridge.c');
const nativeExceptionIdtSource = join(root, 'src/runtime/os/arch/x86_64/native-exception-idt.c');
const nativeExceptionPlatformSource = join(root, 'src/runtime/os/arch/x86_64/native-exception-platform.c');
const nativeDescriptorLoadSource = join(root, 'src/runtime/os/arch/x86_64/native-descriptor-load.c');
const nativeDescriptorLoadAsmSource = join(root, 'src/runtime/os/arch/x86_64/native-descriptor-load.S');
const nativeIsrStubsSource = join(root, 'src/runtime/os/arch/x86_64/native-isr-stubs.S');
const nativeSyscallDispatcherSource = join(root, 'src/runtime/os/arch/x86_64/native-syscall-dispatcher.c');
const nativeSyscallRuntimeBridgeSource = join(root, 'src/runtime/os/arch/x86_64/native-syscall-runtime-bridge.c');
const nativeSyscallGsAbiSource = join(root, 'src/runtime/os/arch/x86_64/native-syscall-gs-cpu-local-abi.c');
const ring3CpuBindingSource = join(root, 'src/runtime/os/arch/x86_64/ring3-cpu-binding.c');
const nativeIdtSource = join(root, 'src/runtime/os/arch/x86_64/native-idt.c');
const nativeTimerIdtSource = join(root, 'src/runtime/os/arch/x86_64/native-timer-idt.c');
const nativePicSource = join(root, 'src/runtime/os/arch/x86_64/native-pic8259.c');
const nativePitSource = join(root, 'src/runtime/os/arch/x86_64/native-pit8254.c');
const nativeRescheduleGateSource = join(root, 'src/runtime/os/arch/x86_64/native-reschedule-gate.c');
const nativeTimerIrqSource = join(root, 'src/runtime/os/arch/x86_64/native-timer-irq.c');
const nativeLegacyTimerPlatformSource = join(root, 'src/runtime/os/arch/x86_64/native-legacy-timer-platform.c');
const nativeTimerIrqStubSource = join(root, 'src/runtime/os/arch/x86_64/native-timer-irq0.S');
for (const file of [pciSource, pciHeader, contractSource, pciProbeSource, virtioPciSource, virtioBlkDiscoverySource, virtioBlkResourcesSource, freestandingMemorySource, bootstrapDmaSource, bootstrapDmaProbeSource, dmaBufferSource, dmaSyncSource, dmaSyncNativeSource, bootstrapPmmSource, bootstrapDirectMapSource, bootstrapPmmProbeSource, pageTableSource, physicalFrameAllocatorSource, kernelStackPmmSource, rootDeviceSource, initramfsParserSource, moduleCatalogSource, pmmRangeReservationSource, initramfsBootSource, initramfsRofsSource, systemSeedContractSource, nativeElf64LoaderSource, nativeElf64PmmBackendSource, nativeUserStackSource, nativeProcessStackAbiSource, nativeProcessImageSource, nativeUserEntrySource, ring3LaunchPreflightSource, nativeGdtTssSource, nativeSchedulerDispatchSource, nativeTssSchedulerHandoffSource, nativeContextSwitchSource, processRuntimeSource, schedulerRuntimeSource, nativeSyscallProcessContextSource, nativeUserPageValidationSource, nativePagedUserCopySource, nativeUserCopyFixupSource, nativeUserCopyAsmSource, nativePagedUserCopyAsmAdapterSource, nativeUserCopyAsmStubSource, nativeExceptionDispatcherSource, nativeExceptionBridgeSource, nativeExceptionIdtSource, nativeExceptionPlatformSource, nativeDescriptorLoadSource, nativeDescriptorLoadAsmSource, nativeIsrStubsSource, nativeSyscallDispatcherSource, nativeSyscallRuntimeBridgeSource, nativeSyscallCpuLocalSource, nativeSyscallGsAbiSource, ring3CpuBindingSource, nativeIdtSource, nativeTimerIdtSource, nativePicSource, nativePitSource, nativeRescheduleGateSource, nativeTimerIrqSource, nativeLegacyTimerPlatformSource, nativeTimerIrqStubSource]) {
  if (!existsSync(file)) throw new Error(`Phase 528 source missing: ${file}`);
}

const temp = mkdtempSync(join(tmpdir(), 'nusantara-phase528-'));
try {
  const pciObject = join(temp, 'pci-config.o');
  const contractObject = join(temp, 'kernel-native-contract.o');
  const pciProbeObject = join(temp, 'pci-enumeration-boot.o');
  const virtioPciObject = join(temp, 'virtio-pci.o');
  const virtioBlkDiscoveryObject = join(temp, 'virtio-block-pci-discovery.o');
  const virtioBlkResourcesObject = join(temp, 'virtio-block-pci-resources.o');
  const freestandingMemoryObject = join(temp, 'freestanding-memory.o');
  const bootstrapDmaObject = join(temp, 'bootstrap-dma-buffer.o');
  const bootstrapDmaProbeObject = join(temp, 'bootstrap-dma-runtime-probe.o');
  const dmaBufferObject = join(temp, 'dma-buffer.o');
  const dmaSyncObject = join(temp, 'dma-sync.o');
  const dmaSyncNativeObject = join(temp, 'dma-sync-native.o');
  const bootstrapPmmObject = join(temp, 'x86-bootstrap-pmm-page-table.o');
  const bootstrapDirectMapObject = join(temp, 'x86-bootstrap-direct-map.o');
  const bootstrapPmmProbeObject = join(temp, 'bootstrap-pmm-runtime-probe.o');
  const pageTableObject = join(temp, 'x86-page-table.o');
  const physicalFrameAllocatorObject = join(temp, 'physical-frame-allocator.o');
  const kernelStackPmmObject = join(temp, 'kernel-stack-pmm.o');
  const rootDeviceObject = join(temp, 'multiboot2-root-device.o');
  const initramfsParserObject = join(temp, 'initramfs-newc-parser.o');
  const moduleCatalogObject = join(temp, 'multiboot2-module-catalog.o');
  const pmmRangeReservationObject = join(temp, 'pmm-range-reservation.o');
  const initramfsBootObject = join(temp, 'initramfs-native-boot.o');
  const initramfsRofsObject = join(temp, 'initramfs-rofs.o');
  const systemSeedContractObject = join(temp, 'system-seed-contract.o');
  const nativeElf64LoaderObject = join(temp, 'native-elf64-loader.o');
  const nativeElf64PmmBackendObject = join(temp, 'native-elf64-pmm-backend.o');
  const nativeUserStackObject = join(temp, 'native-user-stack.o');
  const nativeProcessStackAbiObject = join(temp, 'native-process-stack-abi.o');
  const nativeProcessImageObject = join(temp, 'native-process-image.o');
  const nativeUserEntryObject = join(temp, 'native-user-entry.o');
  const ring3LaunchPreflightObject = join(temp, 'ring3-launch-preflight.o');
  const nativeGdtTssObject = join(temp, 'native-gdt-tss.o');
  const nativeSchedulerDispatchObject = join(temp, 'native-scheduler-dispatch.o');
  const nativeTssSchedulerHandoffObject = join(temp, 'native-tss-scheduler-handoff.o');
  const nativeContextSwitchObject = join(temp, 'native-context-switch.o');
  const processRuntimeObject = join(temp, 'process-runtime.o');
  const schedulerRuntimeObject = join(temp, 'scheduler-runtime.o');
  const nativeSyscallProcessContextObject = join(temp, 'native-syscall-process-context.o');
  const nativeUserPageValidationObject = join(temp, 'native-user-page-validation.o');
  const nativePagedUserCopyObject = join(temp, 'native-paged-user-copy.o');
  const nativeUserCopyFixupObject = join(temp, 'native-user-copy-fixup.o');
  const nativeUserCopyAsmObject = join(temp, 'native-user-copy-asm.o');
  const nativePagedUserCopyAsmAdapterObject = join(temp, 'native-paged-user-copy-asm-adapter.o');
  const nativeUserCopyAsmStubObject = join(temp, 'native-user-copy-asm-stub.o');
  const nativeExceptionDispatcherObject = join(temp, 'native-exception-dispatcher.o');
  const nativeExceptionBridgeObject = join(temp, 'native-exception-bridge.o');
  const nativeExceptionIdtObject = join(temp, 'native-exception-idt.o');
  const nativeExceptionPlatformObject = join(temp, 'native-exception-platform.o');
  const nativeDescriptorLoadObject = join(temp, 'native-descriptor-load.o');
  const nativeDescriptorLoadAsmObject = join(temp, 'native-descriptor-load-asm.o');
  const nativeIsrStubsObject = join(temp, 'native-isr-stubs.o');
  const nativeSyscallDispatcherObject = join(temp, 'native-syscall-dispatcher.o');
  const nativeSyscallRuntimeBridgeObject = join(temp, 'native-syscall-runtime-bridge.o');
  const nativeSyscallCpuLocalObject = join(temp, 'native-syscall-cpu-local.o');
  const nativeSyscallGsAbiObject = join(temp, 'native-syscall-gs-cpu-local-abi.o');
  const ring3CpuBindingObject = join(temp, 'ring3-cpu-binding.o');
  const nativeIdtObject = join(temp, 'native-idt.o');
  const nativeTimerIdtObject = join(temp, 'native-timer-idt.o');
  const nativePicObject = join(temp, 'native-pic8259.o');
  const nativePitObject = join(temp, 'native-pit8254.o');
  const nativeRescheduleGateObject = join(temp, 'native-reschedule-gate.o');
  const nativeTimerIrqObject = join(temp, 'native-timer-irq.o');
  const nativeLegacyTimerPlatformObject = join(temp, 'native-legacy-timer-platform.o');
  const nativeTimerIrqStubObject = join(temp, 'native-timer-irq0.o');
  const nativeElf = join(temp, 'native-modules.elf');
  const nativeBinary = join(temp, 'native-modules.bin');
  const linkerScript = join(temp, 'native-modules.ld');

  const commonFlags = [
    '--target=x86_64-unknown-none-elf', '-std=c11', '-O2',
    '-ffreestanding', '-nostdinc',
    '-isystem', join(root, 'src/runtime/os/freestanding-include'),
    '-isystem', join(root, 'src/runtime/os/arch/x86_64/freestanding'),
    '-I' + join(root, 'src/runtime/os/process'), '-I' + join(root, 'src/runtime/os/scheduler'), '-I' + join(root, 'src/runtime/os/arch/x86_64'),
    '-fno-builtin', '-fno-stack-protector',
    '-fno-pic', '-fno-pie', '-fno-asynchronous-unwind-tables',
    '-fno-unwind-tables', '-ffunction-sections', '-fdata-sections', '-mno-red-zone',
    '-mcmodel=small', '-mno-mmx', '-mno-sse', '-mno-sse2',
    '-Wall', '-Wextra', '-Werror', '-c',
  ];
  run('clang', [...commonFlags, pciSource, '-o', pciObject]);
  run('clang', [...commonFlags, contractSource, '-o', contractObject]);
  run('clang', [...commonFlags, pciProbeSource, '-o', pciProbeObject]);
  run('clang', [...commonFlags, virtioPciSource, '-o', virtioPciObject]);
  run('clang', [...commonFlags, virtioBlkDiscoverySource, '-o', virtioBlkDiscoveryObject]);
  run('clang', [...commonFlags, '-I' + join(root, 'src/runtime/os/arch/x86_64/freestanding'), virtioBlkResourcesSource, '-o', virtioBlkResourcesObject]);
  run('clang', [...commonFlags, freestandingMemorySource, '-o', freestandingMemoryObject]);
  run('clang', [...commonFlags, bootstrapDmaSource, '-o', bootstrapDmaObject]);
  run('clang', [...commonFlags, dmaBufferSource, '-o', dmaBufferObject]);
  run('clang', [...commonFlags, dmaSyncSource, '-o', dmaSyncObject]);
  run('clang', [...commonFlags, dmaSyncNativeSource, '-o', dmaSyncNativeObject]);
  run('clang', [...commonFlags, bootstrapPmmSource, '-o', bootstrapPmmObject]);
  run('clang', [...commonFlags, bootstrapDirectMapSource, '-o', bootstrapDirectMapObject]);

  const multiboot = new Multiboot2HeaderBuilder().addMemoryMapRequestTag(true).build();
  const textOffset = 0x1000 + Math.ceil(multiboot.byteLength / 16) * 16;
  const textPhysicalAddress = 0x0010_0000 + (textOffset - 0x1000);
  // The callback instruction has a fixed size; a dummy address gives the final bootstrap length.
  const bootstrapBuild = X86BootstrapEncoder.generateBootstrapBinary({
    loadAddress: textPhysicalAddress,
    nativeEntryPoint: 0n,
  });
  const bootstrap = bootstrapBuild.codeBytes;
  const bootstrapPmmDefines = [
    '-DNUS_X86_BOOTSTRAP_PMM_ALLOCATE_ADDRESS=0x' + bootstrapBuild.pmmAllocateFrameAddress.toString(16) + 'ULL',
    '-DNUS_X86_BOOTSTRAP_PMM_RELEASE_ADDRESS=0x' + bootstrapBuild.pmmFreeFrameAddress.toString(16) + 'ULL',
  ];
  run('clang', [...commonFlags, ...bootstrapPmmDefines, bootstrapPmmProbeSource, '-o', bootstrapPmmProbeObject]);
  run('clang', [...commonFlags, ...bootstrapPmmDefines, bootstrapDmaProbeSource, '-o', bootstrapDmaProbeObject]);
  run('clang', [...commonFlags, pageTableSource, '-o', pageTableObject]);
  run('clang', [...commonFlags, physicalFrameAllocatorSource, '-o', physicalFrameAllocatorObject]);
  run('clang', [...commonFlags, kernelStackPmmSource, '-o', kernelStackPmmObject]);
  run('clang', [...commonFlags, rootDeviceSource, '-o', rootDeviceObject]);
  run('clang', [...commonFlags, '-I' + join(root, 'src/runtime/os/arch/x86_64/freestanding'), initramfsParserSource, '-o', initramfsParserObject]);
  run('clang', [...commonFlags, moduleCatalogSource, '-o', moduleCatalogObject]);
  run('clang', [...commonFlags, pmmRangeReservationSource, '-o', pmmRangeReservationObject]);
  run('clang', [...commonFlags, initramfsBootSource, '-o', initramfsBootObject]);
  run('clang', [...commonFlags, '-I' + join(root, 'src/runtime/os/arch/x86_64/freestanding'), initramfsRofsSource, '-o', initramfsRofsObject]);
  run('clang', [...commonFlags, systemSeedContractSource, '-o', systemSeedContractObject]);
  run('clang', [...commonFlags, nativeElf64LoaderSource, '-o', nativeElf64LoaderObject]);
  run('clang', [...commonFlags, nativeElf64PmmBackendSource, '-o', nativeElf64PmmBackendObject]);
  run('clang', [...commonFlags, nativeUserStackSource, '-o', nativeUserStackObject]);
  run('clang', [...commonFlags, nativeProcessStackAbiSource, '-o', nativeProcessStackAbiObject]);
  run('clang', [...commonFlags, nativeProcessImageSource, '-o', nativeProcessImageObject]);
  run('clang', [...commonFlags, nativeUserEntrySource, '-o', nativeUserEntryObject]);
  run('clang', [...commonFlags, ring3LaunchPreflightSource, '-o', ring3LaunchPreflightObject]);
  run('clang', [...commonFlags, nativeGdtTssSource, '-o', nativeGdtTssObject]);
  run('clang', [...commonFlags, nativeSchedulerDispatchSource, '-o', nativeSchedulerDispatchObject]);
  run('clang', [...commonFlags, nativeTssSchedulerHandoffSource, '-o', nativeTssSchedulerHandoffObject]);
  run('clang', ['--target=x86_64-unknown-none-elf', '-ffreestanding', '-fno-pic', '-c', nativeContextSwitchSource, '-o', nativeContextSwitchObject]);
  run('clang', [...commonFlags, processRuntimeSource, '-o', processRuntimeObject]);
  run('clang', [...commonFlags, schedulerRuntimeSource, '-o', schedulerRuntimeObject]);
  run('clang', [...commonFlags, nativeSyscallProcessContextSource, '-o', nativeSyscallProcessContextObject]);
  run('clang', [...commonFlags, nativeUserPageValidationSource, '-o', nativeUserPageValidationObject]);
  run('clang', [...commonFlags, nativePagedUserCopySource, '-o', nativePagedUserCopyObject]);
  run('clang', [...commonFlags, nativeUserCopyFixupSource, '-o', nativeUserCopyFixupObject]);
  run('clang', [...commonFlags, nativeUserCopyAsmSource, '-o', nativeUserCopyAsmObject]);
  run('clang', [...commonFlags, nativePagedUserCopyAsmAdapterSource, '-o', nativePagedUserCopyAsmAdapterObject]);
  run('clang', ['--target=x86_64-unknown-none-elf', '-ffreestanding', '-fno-pic', '-c', nativeUserCopyAsmStubSource, '-o', nativeUserCopyAsmStubObject]);
  run('clang', [...commonFlags, nativeExceptionDispatcherSource, '-o', nativeExceptionDispatcherObject]);
  run('clang', [...commonFlags, nativeExceptionBridgeSource, '-o', nativeExceptionBridgeObject]);
  run('clang', [...commonFlags, nativeExceptionIdtSource, '-o', nativeExceptionIdtObject]);
  run('clang', [...commonFlags, nativeExceptionPlatformSource, '-o', nativeExceptionPlatformObject]);
  run('clang', [...commonFlags, nativeDescriptorLoadSource, '-o', nativeDescriptorLoadObject]);
  run('clang', ['--target=x86_64-unknown-none-elf', '-ffreestanding', '-fno-pic', '-c', nativeDescriptorLoadAsmSource, '-o', nativeDescriptorLoadAsmObject]);
  run('clang', ['--target=x86_64-unknown-none-elf', '-ffreestanding', '-fno-pic', '-c', nativeIsrStubsSource, '-o', nativeIsrStubsObject]);
  run('clang', [...commonFlags, nativeSyscallDispatcherSource, '-o', nativeSyscallDispatcherObject]);
  run('clang', [...commonFlags, nativeSyscallRuntimeBridgeSource, '-o', nativeSyscallRuntimeBridgeObject]);
  run('clang', [...commonFlags, nativeSyscallCpuLocalSource, '-o', nativeSyscallCpuLocalObject]);
  run('clang', [...commonFlags, nativeSyscallGsAbiSource, '-o', nativeSyscallGsAbiObject]);
  run('clang', [...commonFlags, ring3CpuBindingSource, '-o', ring3CpuBindingObject]);
  run('clang', [...commonFlags, nativeIdtSource, '-o', nativeIdtObject]);
  run('clang', [...commonFlags, nativeTimerIdtSource, '-o', nativeTimerIdtObject]);
  run('clang', [...commonFlags, nativePicSource, '-o', nativePicObject]);
  run('clang', [...commonFlags, nativePitSource, '-o', nativePitObject]);
  run('clang', [...commonFlags, nativeRescheduleGateSource, '-o', nativeRescheduleGateObject]);
  run('clang', [...commonFlags, nativeTimerIrqSource, '-o', nativeTimerIrqObject]);
  run('clang', [...commonFlags, nativeLegacyTimerPlatformSource, '-o', nativeLegacyTimerPlatformObject]);
  run('clang', ['--target=x86_64-unknown-none-elf', '-ffreestanding', '-fno-pic', '-c', nativeTimerIrqStubSource, '-o', nativeTimerIrqStubObject]);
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
  run('ld.lld', ['-m', 'elf_x86_64', '-T', linkerScript, pciProbeObject, virtioPciObject, virtioBlkDiscoveryObject, virtioBlkResourcesObject, freestandingMemoryObject, bootstrapDmaObject, bootstrapDmaProbeObject, dmaBufferObject, dmaSyncObject, dmaSyncNativeObject, bootstrapPmmProbeObject, pageTableObject, bootstrapPmmObject, bootstrapDirectMapObject, kernelStackPmmObject, physicalFrameAllocatorObject, rootDeviceObject, initramfsParserObject, moduleCatalogObject, pmmRangeReservationObject, initramfsBootObject, initramfsRofsObject, systemSeedContractObject, nativeElf64LoaderObject, nativeElf64PmmBackendObject, nativeUserStackObject, nativeProcessStackAbiObject, nativeProcessImageObject, nativeUserEntryObject, ring3LaunchPreflightObject, nativeGdtTssObject, nativeSchedulerDispatchObject, nativeTssSchedulerHandoffObject, nativeContextSwitchObject, processRuntimeObject, schedulerRuntimeObject, nativeSyscallProcessContextObject, nativeUserPageValidationObject, nativePagedUserCopyObject, nativeUserCopyFixupObject, nativeUserCopyAsmObject, nativePagedUserCopyAsmAdapterObject, nativeUserCopyAsmStubObject, nativeExceptionDispatcherObject, nativeExceptionBridgeObject, nativeExceptionIdtObject, nativeExceptionPlatformObject, nativeDescriptorLoadObject, nativeDescriptorLoadAsmObject, nativeIsrStubsObject, nativeSyscallDispatcherObject, nativeSyscallRuntimeBridgeObject, nativeSyscallCpuLocalObject, nativeSyscallGsAbiObject, ring3CpuBindingObject, nativeIdtObject, nativeTimerIdtObject, nativePicObject, nativePitObject, nativeRescheduleGateObject, nativeTimerIrqObject, nativeLegacyTimerPlatformObject, nativeTimerIrqStubObject, pciObject, contractObject, '-o', nativeElf]);
  const symbols = execFileSync('llvm-readelf', ['-s', nativeElf], { encoding: 'utf8' });
  for (const symbol of ['nusantara_kernel_native_pci_probe', 'nus_pci_cf8cfc_init', 'nus_pci_cf8cfc_read32', 'nus_x86_64_in32', 'nus_x86_64_out32', 'nusantara_kernel_native_contract', 'nusantara_kernel_native_bootstrap_pmm_probe', 'nus_x86_64_bootstrap_pmm_page_table_init', 'nus_x86_64_bootstrap_direct_map_resolve', 'nus_x86_64_pt_map_mmio_page', 'nus_x86_64_pt_unmap_mmio_page', 'nus_x86_64_kernel_stack_pmm_init', 'nus_x86_64_kernel_stack_pmm_map', 'nus_x86_64_kernel_stack_pmm_unmap', 'nusantara_os_pmm_init', 'nusantara_os_pmm_allocate', 'nusantara_os_pmm_free', 'nus_mb2_parse_root_device', 'nus_mb2_find_module', 'nus_initramfs_newc_walk', 'nusantara_kernel_native_initramfs_probe', 'nus_initramfs_rofs_mount', 'nus_initramfs_rofs_lookup', 'nus_initramfs_rofs_read', 'nus_system_seed_validate', 'nus_elf64_load_user_image', 'nus_elf64_pmm_backend_init', 'nus_x86_64_native_user_stack_init', 'nus_x86_64_process_stack_abi_build', 'nus_x86_64_process_image_create_with_stack_abi', 'nus_x86_64_process_image_create_from_initramfs', 'nus_x86_64_user_entry_prepare_sysv', 'nus_x86_64_ring3_launch_preflight', 'nus_x86_64_native_gdt_tss_install', 'nus_x86_64_scheduler_yield', 'nus_x86_64_scheduler_yield_with_tss', 'nus_x86_64_context_switch', 'nus_x86_64_resolve_syscall_process_context', 'nus_x86_64_validate_user_range', 'nus_x86_64_copy_from_user_paged', 'nus_x86_64_user_copy_scope_begin', 'nus_x86_64_user_copy_page_fault', 'nus_x86_64_user_copy_scope_end', 'nus_x86_64_copy_from_user_fault_scoped', 'nus_x86_64_copy_to_user_fault_scoped', 'nus_x86_64_copy_bytes_from_user_asm', 'nus_x86_64_copy_bytes_to_user_asm', 'nus_x86_64_copy_from_user_fault_ip', 'nus_x86_64_copy_from_user_fixup_ip', 'nus_x86_64_copy_to_user_fault_ip', 'nus_x86_64_copy_to_user_fixup_ip', 'nus_x86_64_paged_user_copy_asm_adapter_init', 'nus_x86_64_paged_user_copy_asm_acquire', 'nus_x86_64_paged_user_copy_asm_release', 'nus_x86_64_paged_user_copy_asm_from_user', 'nus_x86_64_paged_user_copy_asm_to_user', 'nus_x86_64_exception_dispatcher_init', 'nus_x86_64_exception_dispatch_frame', 'nus_x86_64_exception_dispatch', 'nus_x86_64_exception_bridge_install', 'nus_x86_64_native_exception_idt_configure', 'nus_x86_64_exception_platform_activate', 'nus_x86_64_native_arch_gdt_tss_ops', 'nus_x86_64_native_arch_idt_ops', 'nus_x86_64_arch_load_gdt', 'nus_x86_64_arch_load_task_register', 'nus_x86_64_arch_load_idt', 'nus_x86_64_exception_stub_table', 'nus_x86_64_isr_common', 'nus_x86_64_dispatch_syscall', 'nus_x86_64_syscall_dispatch_from_cpu_local', 'nus_x86_64_syscall_cpu_local_init', 'nus_x86_64_syscall_cpu_local_begin', 'nus_x86_64_gs_cpu_local_init', 'nus_x86_64_gs_cpu_local_validate', 'nus_x86_64_ring3_cpu_binding_prepare', 'nus_virtio_blk_pci_discover', 'nus_virtio_blk_pci_probe_resources', 'nus_virtio_pci_parse_capabilities', 'nusantara_kernel_native_bootstrap_dma_probe', 'nus_x86_64_bootstrap_dma_allocate', 'nus_x86_64_dma_sync_ops_init', 'nus_x86_64_native_idt_attach', 'nus_x86_64_native_timer_idt_configure', 'nus_x86_64_pic8259_init', 'nus_x86_64_pit8254_set_frequency', 'nus_x86_64_reschedule_gate_request', 'nus_x86_64_timer_irq_dispatch', 'nus_x86_64_legacy_timer_platform_start', 'nus_x86_64_timer_irq0_stub']) {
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
    phase528NativeKernelBuildPipeline: true,
    nativeElf64UserLoaderLinked: true,
    nativeElf64PmmBackendLinked: true,
    nativeUserStackLinked: true,
    nativeProcessStackAbiLinked: true,
    nativeProcessImageLinked: true,
    nativeInitramfsProcessImageEntryLinked: true,
    nativeInitramfsProcessImageInvokedAtRuntime: false,
    nativeInitramfsProcessImageIntegrationBoundary: 'The bounded /init reader is compiled, linked, and symbol-checked. Boot does not yet construct the live process/address-space/scheduler objects or transfer control to Ring 3.',
    nativeUserEntryLinked: true,
    nativeRing3LaunchPreflightLinked: true,
    nativeGdtTssLinked: true,
    nativeSchedulerDispatchLinked: true,
    nativeTssSchedulerHandoffLinked: true,
    nativeContextSwitchAssemblyLinked: true,
    nativeSchedulerHandoffActivatedAtRuntime: false,
    nativeSyscallCpuLocalLinked: true,
    nativeSyscallGsCpuLocalAbiLinked: true,
    nativeRing3CpuBindingLinked: true,
    nativeSyscallProcessContextLinked: true,
    nativeUserPageValidationLinked: true,
    nativePagedUserCopyLinked: true,
    nativeExceptionDispatcherLinked: true,
    nativeExceptionBridgeLinked: true,
    nativeExceptionIdtConfiguratorLinked: true,
    nativeExceptionPlatformCoordinatorLinked: true,
    nativeExceptionPlatformActivatedAtRuntime: false,
    nativeExceptionIsrStubsLinked: true,
    nativeExceptionBridgeInstalledAtRuntime: false,
    nativeExceptionIdtLoadedAtRuntime: false,
    nativeExceptionRuntimeIntegrationBoundary: 'Native exception dispatcher, bridge, IDT configurator, and ISR stubs are linked. Boot-time per-CPU dispatcher publication, live GDT/TSS and IST setup, IDT gate installation, LIDT, and QEMU exception delivery remain unactivated.',
    nativeSyscallDispatcherLinked: true,
    nativeSyscallRuntimeBridgeLinked: true,
    nativeSyscallHardwareEntryCallsRuntimeBridge: false,
    nativeSyscallHardwareEntryActivatedByNativePayload: false,
    nativeProcessLaunchInvokedAtRuntime: false,
    nativeProcessLaunchIntegrationBoundary: 'ELF64 PMM backend, user stack, System V initial stack, user-entry descriptor, Ring-3 preflight, and GDT/TSS modules are linked into the native payload. The bootstrap does not construct their live callback/PMM/page-table objects, activate a user address space, execute IRETQ, or launch /init.',
    nativeElf64UserLoaderInvokedAtRuntime: false,
    nativeElf64UserLoaderIntegrationBoundary: 'The bounded transactional ELF64 loader, PMM mapping backend, user stack, process-image coordinator, initial System V stack builder, user-entry descriptor, Ring-3 preflight, and GDT/TSS manager are compiled and linked into the native x86_64 payload. Runtime callbacks, process creation, address-space activation, IRETQ, and initramfs /init launch remain unwired.',
    phase597BootstrapPmmRuntimeWiring: true,
    architecture: 'x86_64',
    format: 'ELF64',
    nativePayloadIncludedInExecutableLoadSegment: true,
    nativePayloadExecutedByBootstrap: true,
    nativePciProbeExecutedBeforeBootSentinel: true,
    nativeBootstrapPmmProbeExecutedBeforePciEnumeration: true,
    bootstrapPmmAllocateAddress: '0x' + bootstrapBuild.pmmAllocateFrameAddress.toString(16),
    bootstrapPmmReleaseAddress: '0x' + bootstrapBuild.pmmFreeFrameAddress.toString(16),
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
    modules: ['pci-config.c', 'kernel-native-contract.c', 'pci-enumeration-boot.c', 'virtio-pci.c', 'virtio-block-pci-discovery.c', 'virtio-block-pci-resources.c', 'freestanding-memory.c', 'bootstrap-dma-buffer.c', 'bootstrap-dma-runtime-probe.c', 'dma-buffer.c', 'dma-sync.c', 'dma-sync-native.c', 'bootstrap-pmm-runtime-probe.c', 'x86-bootstrap-pmm-page-table.c', 'x86-bootstrap-direct-map.c', 'x86-page-table.c', 'physical-frame-allocator.c', 'kernel-stack-pmm.c', '09-multiboot2-root-device.c', '09-multiboot2-module.c', '09-initramfs-newc.c', '09-pmm-range-reservation.c', '09-initramfs-rofs.c', '09-system-seed-contract.c', 'initramfs-native-boot.c', 'native-elf64-loader.c', 'native-elf64-pmm-backend.c', 'native-user-stack.c', 'native-process-stack-abi.c', 'native-process-image.c', 'native-user-entry.c', 'ring3-launch-preflight.c', 'native-gdt-tss.c', 'native-scheduler-dispatch.c', 'native-tss-scheduler-handoff.c', 'native-context-switch.S', 'process.c', 'scheduler.c', 'native-syscall-process-context.c', 'native-user-page-validation.c', 'native-paged-user-copy.c', 'native-user-copy-fixup.c', 'native-user-copy-asm.c', 'native-paged-user-copy-asm-adapter.c', 'native-user-copy-asm.S', 'native-exception-dispatcher.c', 'native-exception-bridge.c', 'native-exception-idt.c', 'native-exception-platform.c', 'native-descriptor-load.c', 'native-descriptor-load.S', 'native-isr-stubs.S', 'native-syscall-dispatcher.c', 'native-syscall-runtime-bridge.c', 'native-syscall-cpu-local.c', 'native-syscall-gs-cpu-local-abi.c', 'ring3-cpu-binding.c', 'native-idt.c', 'native-timer-idt.c', 'native-pic8259.c', 'native-pit8254.c', 'native-reschedule-gate.c', 'native-timer-irq.c', 'native-legacy-timer-platform.c', 'native-timer-irq0.S'],
    nativeMultiboot2RootPartuuidParserLinked: true,
    nativeMultiboot2RootPartuuidParserExecutedBeforeBootSentinel: true,
    nativeInitramfsNewcParserLinked: true,
    nativeInitramfsNewcParserInvokedAtRuntime: true,
    nativeInitramfsModuleReservationWiredAtRuntime: true,
    nativeInitramfsMountedAsRoot: false,
    nativeInitramfsReadOnlyRootMountedAtRuntime: true,
    nativeSystemSeedContractValidatedAtRuntime: true,
    nativeSystemSeedContractScope: 'Checks required metadata directories, release identity, Indonesian locale, and boot status; does not launch /init or claim complete userspace.',
    nativeInitramfsReadOnlyRootEntryCapacity: 256,
    nativeInitramfsReadOnlyRootScope: 'A bounded read-only view over the metadata seed archive; this is not a complete operating-system root filesystem and does not provide /init or persistent writes.',
    nativeInitramfsNewcParserIntegrationBoundary: 'The x86_64 boot callback discovers and reserves the named Multiboot2 seed module, resolves it through the bounded direct map, and validates the newc archive. It does not mount a root namespace or launch /init.',
    nativeVirtioBlockPciDiscoveryLinked: true,
    nativeVirtioBlockPciDiscoveryExecutedBeforeBootSentinel: true,
    nativeVirtioBlockPciDiscoveryScope: 'Read-only PCI configuration discovery; no BAR mapping, DMA, Bus Master Enable or disk I/O.',
    nativeVirtioBlockPciResourceProbeLinked: true,
    nativeVirtioBlockPciResourceProbeExecutedAtRuntime: false,
    nativeVirtioBlockPciResourceProbeScope: 'Quiescence-gated BAR sizing and capability-range validation are linked for future driver bring-up; the native boot path does not yet claim device quiescence or invoke BAR sizing.',
    nativeBootstrapPmmDmaBufferProbeLinked: true,
    nativeBootstrapPmmDmaBufferProbeExecutedBeforeBootSentinel: true,
    nativeBootstrapPmmDmaBufferScope: 'Allocates, validates direct-map alias and releases contiguous bootstrap PMM frames; does not submit device DMA.',
    nativeKernelStackPmmLinked: true,
    nativeKernelStackPmmInvokedAtRuntime: false,
    nativeKernelStackPmmIntegrationBoundary: 'Not initialized by boot path: bootstrap PMM ABI, memory-map reservation, active page-table context, and synchronous SMP TLB invalidation are not yet bridged.',
    nativeLegacyTimerSubsystemLinked: true,
    nativeLegacyTimerSubsystemInvokedAtRuntime: false,
    nativeLegacyTimerSubsystemIntegrationBoundary: 'PIC/PIT/IDT/IRQ0 bridge and deferred reschedule gate are compiled and linked. The BSP boot path does not yet attach the live bootstrap IDT, initialize a persistent per-CPU timer platform, or unmask IRQ0. No timer interrupt delivery is claimed.'
  };
  writeFileSync(`${outputPath}.native.json`, JSON.stringify(manifest, null, 2) + '\n');
  console.log('[LULUS] Modul ELF64 PMM, user stack, process image, Ring-3 preflight, GDT/TSS, dan kernel-stack terkompilasi serta tertaut; runtime activation belum dilakukan.');
  console.log(JSON.stringify(manifest, null, 2));
} finally {
  rmSync(temp, { recursive: true, force: true });
}
