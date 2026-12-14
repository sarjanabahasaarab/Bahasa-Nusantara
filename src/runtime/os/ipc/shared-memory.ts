/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA OS - Explicit Shared Memory Manager
 * Target Milestone: Phase 50 (v0.50.0)
 */

import { ProcessID } from '../process/types';
import { AddressSpace, UserRegionType } from '../memory/address-space';
import { PagePermissions, PAGE_SIZE } from '../memory/types';
import { KernelABI } from '../abi/kernel-abi';

const VALID_PERMISSION_MASK =
  PagePermissions.READ | PagePermissions.WRITE | PagePermissions.EXECUTE | PagePermissions.USER;
const MAX_REGION_SIZE_BYTES = 64 * 1024 * 1024;

function isValidPid(pid: ProcessID): boolean {
  return Number.isSafeInteger(pid) && pid >= 0;
}

function isValidRegionId(regionId: string): boolean {
  return typeof regionId === 'string' &&
    regionId.length > 0 &&
    regionId.length <= 128 &&
    /^[a-zA-Z0-9][a-zA-Z0-9_.-]*$/.test(regionId);
}

export class SharedMemoryManager {
  private static instance?: SharedMemoryManager;
  private nextSimulatedPhysicalFrame = 0x0050_0000n;
  private readonly sharedRegions: Map<
    string,
    {
      id: string;
      ownerPid: ProcessID;
      physicalFrames: bigint[];
      sizeBytes: number;
      authorizedPids: Set<ProcessID>;
    }
  > = new Map();

  public static getInstance(): SharedMemoryManager {
    if (!this.instance) this.instance = new SharedMemoryManager();
    return this.instance;
  }

  public createRegion(regionId: string, ownerPid: ProcessID, sizeBytes: number): boolean {
    if (
      !isValidRegionId(regionId) ||
      !isValidPid(ownerPid) ||
      !Number.isSafeInteger(sizeBytes) ||
      sizeBytes <= 0 ||
      sizeBytes > MAX_REGION_SIZE_BYTES ||
      this.sharedRegions.has(regionId)
    ) return false;

    const pageCount = Math.ceil(sizeBytes / PAGE_SIZE);
    if (!Number.isSafeInteger(pageCount) || pageCount <= 0) return false;

    const frames: bigint[] = [];
    for (let i = 0; i < pageCount; i++) {
      // Frame fisik deterministik simulasi; allocator fisik akan menggantikannya.
      frames.push(this.nextSimulatedPhysicalFrame);
      this.nextSimulatedPhysicalFrame += BigInt(PAGE_SIZE);
    }

    this.sharedRegions.set(regionId, {
      id: regionId,
      ownerPid,
      physicalFrames: frames,
      sizeBytes,
      authorizedPids: new Set([ownerPid]),
    });
    return true;
  }

  public grantAccess(regionId: string, ownerPid: ProcessID, targetPid: ProcessID): boolean {
    if (!isValidRegionId(regionId) || !isValidPid(ownerPid) || !isValidPid(targetPid)) return false;
    const reg = this.sharedRegions.get(regionId);
    if (!reg || reg.ownerPid !== ownerPid) return false;
    reg.authorizedPids.add(targetPid);
    return true;
  }

  public attach(
    regionId: string,
    processPid: ProcessID,
    addressSpace: AddressSpace,
    targetVirtualAddress: bigint,
    permissions: PagePermissions = PagePermissions.USER_READ_WRITE
  ): boolean {
    if (
      !isValidRegionId(regionId) ||
      !isValidPid(processPid) ||
      !(addressSpace instanceof AddressSpace) ||
      typeof targetVirtualAddress !== 'bigint' ||
      targetVirtualAddress % BigInt(PAGE_SIZE) !== 0n ||
      !Number.isSafeInteger(permissions) ||
      permissions < 0 ||
      permissions > VALID_PERMISSION_MASK ||
      (permissions & ~VALID_PERMISSION_MASK) !== 0 ||
      (permissions & PagePermissions.READ) === 0
    ) return false;

    const reg = this.sharedRegions.get(regionId);
    if (!reg || !reg.authorizedPids.has(processPid)) return false;

    const mappedSize = reg.physicalFrames.length * PAGE_SIZE;
    if (
      !Number.isSafeInteger(mappedSize) ||
      !KernelABI.isUserPointerValid(targetVirtualAddress, mappedSize)
    ) return false;

    const addressSpaceRegionId = `shm_${regionId}`;
    if (addressSpace.getRegion(addressSpaceRegionId)) return false;

    const start = targetVirtualAddress;
    const end = start + BigInt(mappedSize);
    const overlapsRegion = addressSpace.getAllRegions().some(existing => {
      if (!Number.isSafeInteger(existing.sizeBytes) || existing.sizeBytes <= 0) return false;
      const existingStart = existing.virtualAddress;
      const existingEnd = existingStart + BigInt(existing.sizeBytes);
      return start < existingEnd && existingStart < end;
    });
    if (overlapsRegion) return false;

    // Preflight seluruh halaman agar pemetaan yang sudah ada tidak tertimpa.
    const virtualPages: bigint[] = [];
    for (let i = 0; i < reg.physicalFrames.length; i++) {
      const virtualAddress = start + BigInt(i * PAGE_SIZE);
      if (addressSpace.translate(virtualAddress) !== null) return false;
      virtualPages.push(virtualAddress);
    }

    // Jika satu pemetaan gagal, batalkan halaman yang sudah dipasang tanpa
    // membebaskan frame simulasi yang dimiliki region shared memory.
    const mappedPages: bigint[] = [];
    try {
      for (let i = 0; i < virtualPages.length; i++) {
        const mapped = addressSpace.mapPage(virtualPages[i], reg.physicalFrames[i], permissions, true);
        if (!mapped) throw new Error('Pemetaan halaman shared memory gagal.');
        mappedPages.push(virtualPages[i]);
      }

      addressSpace.addRegion({
        id: addressSpaceRegionId,
        type: UserRegionType.SHARED_MEMORY,
        virtualAddress: targetVirtualAddress,
        sizeBytes: reg.sizeBytes,
        permissions,
        isShared: true,
        name: `SHM_${regionId}`,
      });
      return true;
    } catch {
      for (const virtualAddress of mappedPages) addressSpace.unmapPage(virtualAddress, false);
      return false;
    }
  }
}
