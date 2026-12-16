/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Phase 240 — Bridge desktop software compositor to a live kernel-mapped
 * 32-bit linear framebuffer. Physical mapping remains the native HAL's job.
 */
import type { KanvasFramebuffer } from './framebuffer';
import type { PersegiLayar } from '../core/desktop-compositor';
import {
  BackendFramebufferLinearDesktop,
  BackendFramebufferTidakTersedia,
  type BackendPresentasiDesktop,
  type HasilPresentasiFramebufferDesktop,
} from './desktop-framebuffer-backend';
import type { MappedFramebuffer } from '../../runtime/os/drivers/mapped-framebuffer';

const backendTidakTersedia = new BackendFramebufferTidakTersedia();

/**
 * Adapts a successfully mapped kernel framebuffer to the desktop compositor.
 *
 * The adapter never maps physical memory itself. It refuses to render after
 * MappedFramebuffer.tutup(), so stale views are not written after unmapping.
 * Only 32-bit RGB/BGR surfaces are supported by the current desktop rasterizer.
 */
export class BackendFramebufferKernelDesktop implements BackendPresentasiDesktop {
  private readonly backend: BackendFramebufferLinearDesktop;

  public constructor(private readonly framebuffer: MappedFramebuffer) {
    if (!framebuffer || !framebuffer.aktif) {
      throw new Error('Framebuffer kernel harus sudah dipetakan dan aktif.');
    }
    const config = framebuffer.surface.config;
    if (config.bitsPerPixel !== 32) {
      throw new RangeError('Backend desktop kernel saat ini memerlukan framebuffer 32-bit.');
    }
    this.backend = new BackendFramebufferLinearDesktop({
      lebar: config.width,
      tinggi: config.height,
      strideByte: config.pitch,
      format: config.channelOrder === 'RGB' ? 'rgba8888' : 'bgra8888',
      buffer: framebuffer.surface.getMemoryView(),
    });
  }

  public get status(): 'siap' | 'tidak_tersedia' {
    return this.framebuffer.aktif ? 'siap' : 'tidak_tersedia';
  }

  public tampilkan(
    sumber: KanvasFramebuffer,
    posisiX: number,
    posisiY: number,
    damage: readonly PersegiLayar[],
  ): Promise<HasilPresentasiFramebufferDesktop> {
    if (!this.framebuffer.aktif) {
      return backendTidakTersedia.tampilkan(sumber, posisiX, posisiY, damage);
    }
    return this.backend.tampilkan(sumber, posisiX, posisiY, damage);
  }
}
