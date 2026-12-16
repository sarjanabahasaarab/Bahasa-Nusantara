/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Phase 228 — Backend framebuffer linear untuk renderer desktop.
 *
 * Buffer disediakan oleh host/platform. Modul ini TIDAK memetakan alamat fisik,
 * mengaktifkan MMU, atau mengklaim telah terhubung ke framebuffer kernel.
 */
import { KanvasFramebuffer } from './framebuffer';
import { PersegiLayar } from '../core/desktop-compositor';

export type FormatPikselFramebufferDesktop = 'rgba8888' | 'bgra8888' | 'rgbx8888' | 'bgrx8888';

export interface TargetFramebufferDesktop {
  readonly lebar: number;
  readonly tinggi: number;
  readonly strideByte: number;
  readonly format: FormatPikselFramebufferDesktop;
  readonly buffer: Uint8Array;
  readonly flush?: (damage: readonly PersegiLayar[]) => void | Promise<void>;
}

export interface HasilPresentasiFramebufferDesktop {
  readonly berhasil: boolean;
  readonly alasan?: 'BACKEND_TIDAK_TERSEDIA';
  readonly pikselDitulis: number;
  readonly areaDiperbarui: readonly PersegiLayar[];
}

export interface BackendPresentasiDesktop {
  readonly status: 'siap' | 'tidak_tersedia';
  tampilkan(
    sumber: KanvasFramebuffer,
    posisiX: number,
    posisiY: number,
    damage: readonly PersegiLayar[]
  ): Promise<HasilPresentasiFramebufferDesktop>;
}

/** Menulis raster RGBA software ke view framebuffer linear milik host. */
export class BackendFramebufferLinearDesktop implements BackendPresentasiDesktop {
  public readonly status = 'siap' as const;
  private totalFrame = 0;
  private totalPikselDitulis = 0;

  constructor(private readonly target: TargetFramebufferDesktop) {
    const { lebar, tinggi, strideByte, buffer } = target;
    if (![lebar, tinggi, strideByte].every(Number.isSafeInteger) || lebar <= 0 || tinggi <= 0) {
      throw new RangeError('Dimensi framebuffer harus bilangan bulat positif.');
    }
    if (strideByte < lebar * 4) {
      throw new RangeError('Stride framebuffer lebih kecil dari lebar × 4 byte.');
    }
    if (!Number.isSafeInteger(strideByte * tinggi) || buffer.byteLength < strideByte * tinggi) {
      throw new RangeError('Buffer framebuffer tidak mencakup seluruh baris layar.');
    }
    if (!['rgba8888', 'bgra8888', 'rgbx8888', 'bgrx8888'].includes(target.format)) {
      throw new RangeError('Format piksel framebuffer tidak didukung.');
    }
  }

  public async tampilkan(
    sumber: KanvasFramebuffer,
    posisiX: number,
    posisiY: number,
    damage: readonly PersegiLayar[]
  ): Promise<HasilPresentasiFramebufferDesktop> {
    if (!Number.isFinite(posisiX) || !Number.isFinite(posisiY)) {
      throw new RangeError('Posisi permukaan harus berupa angka terbatas.');
    }
    if (sumber.piksel.byteLength < sumber.lebar * sumber.tinggi * 4) {
      throw new RangeError('Raster sumber tidak mencakup seluruh piksel.');
    }
    const originX = Math.round(posisiX);
    const originY = Math.round(posisiY);
    const area: PersegiLayar[] = [];
    let pikselDitulis = 0;
    for (const rect of damage) {
      if (![rect.x, rect.y, rect.lebar, rect.tinggi].every(Number.isFinite) || rect.lebar <= 0 || rect.tinggi <= 0) continue;
      const left = Math.max(0, Math.ceil(rect.x), Math.ceil(originX));
      const top = Math.max(0, Math.ceil(rect.y), Math.ceil(originY));
      const right = Math.min(this.target.lebar, Math.floor(rect.x + rect.lebar), Math.floor(originX + sumber.lebar));
      const bottom = Math.min(this.target.tinggi, Math.floor(rect.y + rect.tinggi), Math.floor(originY + sumber.tinggi));
      if (right <= left || bottom <= top) continue;
      const clipped = { x: left, y: top, lebar: right - left, tinggi: bottom - top };
      area.push(clipped);
      for (let y = top; y < bottom; y++) {
        const sourceY = y - originY;
        const sourceX = left - originX;
        const sourceOffset = (sourceY * sumber.lebar + sourceX) * 4;
        const targetOffset = y * this.target.strideByte + left * 4;
        for (let x = 0; x < clipped.lebar; x++) {
          const si = sourceOffset + x * 4;
          const di = targetOffset + x * 4;
          const r = sumber.piksel[si];
          const g = sumber.piksel[si + 1];
          const b = sumber.piksel[si + 2];
          const a = sumber.piksel[si + 3];
          if (this.target.format === 'bgra8888' || this.target.format === 'bgrx8888') {
            this.target.buffer[di] = b;
            this.target.buffer[di + 1] = g;
            this.target.buffer[di + 2] = r;
          } else {
            this.target.buffer[di] = r;
            this.target.buffer[di + 1] = g;
            this.target.buffer[di + 2] = b;
          }
          this.target.buffer[di + 3] = this.target.format.endsWith('x8888') ? 255 : a;
          pikselDitulis++;
        }
      }
    }
    if (area.length) {
      await this.target.flush?.(area);
      this.totalFrame++;
      this.totalPikselDitulis += pikselDitulis;
    }
    return { berhasil: true, pikselDitulis, areaDiperbarui: area };
  }

  public statistik(): { frame: number; pikselDitulis: number } {
    return { frame: this.totalFrame, pikselDitulis: this.totalPikselDitulis };
  }
}

/** Backend aman untuk host tanpa framebuffer: tidak menyentuh memori layar. */
export class BackendFramebufferTidakTersedia implements BackendPresentasiDesktop {
  public readonly status = 'tidak_tersedia' as const;

  public async tampilkan(
    _sumber: KanvasFramebuffer,
    _posisiX: number,
    _posisiY: number,
    _damage: readonly PersegiLayar[]
  ): Promise<HasilPresentasiFramebufferDesktop> {
    return {
      berhasil: false,
      alasan: 'BACKEND_TIDAK_TERSEDIA',
      pikselDitulis: 0,
      areaDiperbarui: [],
    };
  }
}
