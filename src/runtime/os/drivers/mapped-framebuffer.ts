/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * PHASE 96 — HAL contract for safely exposing a physical framebuffer.
 *
 * This module does not perform privileged mapping itself. A native HAL must
 * implement the mapper with page-table attributes and device-specific checks.
 */
import {
  LinearFramebufferSurface,
  type LinearFramebufferConfig,
} from './linear-framebuffer-surface.js';
import { drawNusantaraBootSplash, drawNusantaraBootSplashFrame } from './nusantara-boot-splash.js';
import type { ValidatedFramebufferMode } from '../boot/multiboot2-framebuffer-mode.js';

export type FramebufferCachePolicy = 'write-combining' | 'uncached';

export interface PhysicalFramebufferMapper {
  mapPhysicalRange(
    pageAlignedBase: bigint,
    pageAlignedLength: bigint,
    cachePolicy: FramebufferCachePolicy,
  ): Uint8Array;
  unmapPhysicalRange(pageAlignedBase: bigint, pageAlignedLength: bigint): void;
}

export interface FramebufferMappingOptions {
  pageSize?: bigint;
  cachePolicy?: FramebufferCachePolicy;
}

export class MappedFramebuffer {
  public readonly surface: LinearFramebufferSurface;
  public readonly physicalBase: bigint;
  private active = true;

  private constructor(
    private readonly mapper: PhysicalFramebufferMapper,
    public readonly config: Readonly<LinearFramebufferConfig>,
    public readonly physicalAddress: bigint,
    public readonly physicalLength: bigint,
    public readonly physicalBaseAligned: bigint,
    public readonly mappedLength: bigint,
    public readonly byteOffset: number,
    memory: Uint8Array,
  ) {
    this.physicalBase = physicalBaseAligned;
    this.surface = new LinearFramebufferSurface(config, memory.subarray(
      byteOffset, byteOffset + Number(physicalLength),
    ));
  }

  public static buka(
    mapper: PhysicalFramebufferMapper,
    mode: ValidatedFramebufferMode,
    options: FramebufferMappingOptions = {},
  ): MappedFramebuffer {
    if (!mapper || typeof mapper.mapPhysicalRange !== 'function' ||
        typeof mapper.unmapPhysicalRange !== 'function') {
      throw new TypeError('HAL framebuffer mapper tidak lengkap.');
    }
    if (!mode || typeof mode.physicalAddress !== 'bigint' ||
        typeof mode.byteLength !== 'bigint' || mode.physicalAddress <= 0n ||
        mode.byteLength <= 0n) {
      throw new RangeError('Deskriptor framebuffer tervalidasi tidak sah.');
    }
    const pageSize = options.pageSize ?? 4096n;
    if (pageSize <= 0n || (pageSize & (pageSize - 1n)) !== 0n) {
      throw new RangeError('Ukuran halaman harus pangkat dua positif.');
    }
    const cachePolicy = options.cachePolicy ?? 'write-combining';
    if (cachePolicy !== 'write-combining' && cachePolicy !== 'uncached') {
      throw new RangeError('Kebijakan cache framebuffer tidak didukung.');
    }

    const base = mode.physicalAddress & ~(pageSize - 1n);
    const offset = mode.physicalAddress - base;
    const span = offset + mode.byteLength;
    const length = ((span + pageSize - 1n) / pageSize) * pageSize;
    const end = base + length;
    if (end <= base || end > (1n << 64n) ||
        length > BigInt(Number.MAX_SAFE_INTEGER) ||
        offset > BigInt(Number.MAX_SAFE_INTEGER) ||
        mode.byteLength > BigInt(Number.MAX_SAFE_INTEGER)) {
      throw new RangeError('Rentang pemetaan framebuffer tidak aman atau overflow.');
    }

    const view = mapper.mapPhysicalRange(base, length, cachePolicy);
    if (!(view instanceof Uint8Array) || view.byteLength < Number(length)) {
      try { mapper.unmapPhysicalRange(base, length); } catch { /* preserve primary error */ }
      throw new RangeError('HAL mengembalikan view framebuffer yang lebih kecil dari pemetaan.');
    }

    try {
      return new MappedFramebuffer(
        mapper, mode.config, mode.physicalAddress, mode.byteLength,
        base, length, Number(offset), view,
      );
    } catch (error) {
      mapper.unmapPhysicalRange(base, length);
      throw error;
    }
  }

  public get aktif(): boolean {
    return this.active;
  }

  /**
   * PHASE 219 — Draw only through a live, successfully mapped HAL surface.
   * A parsed/validated boot descriptor alone cannot call this method.
   */
  public tampilkanSplashNusantara(frame = 0): boolean {
    if (!this.active) return false;
    if (frame === 0) return drawNusantaraBootSplash(this.surface);
    return drawNusantaraBootSplashFrame(this.surface, frame);
  }

  /** Unmaps exactly the page-aligned range originally requested. */
  public tutup(): void {
    if (!this.active) return;
    this.mapper.unmapPhysicalRange(this.physicalBaseAligned, this.mappedLength);
    this.active = false;
  }
}
