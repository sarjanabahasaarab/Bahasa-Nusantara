/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Bounded linear-framebuffer surface.
 * This is a memory-backed rendering primitive; mapping physical MMIO/RAM and
 * switching hardware modes remain responsibilities of the native kernel/HAL.
 */

export type FramebufferChannelOrder = 'RGB' | 'BGR';

export interface LinearFramebufferConfig {
  width: number;
  height: number;
  pitch: number;
  bitsPerPixel: 24 | 32;
  channelOrder: FramebufferChannelOrder;
}

export interface RgbColor {
  red: number;
  green: number;
  blue: number;
  alpha?: number;
}

function validByte(value: number): boolean {
  return Number.isInteger(value) && value >= 0 && value <= 255;
}

export class LinearFramebufferSurface {
  public readonly config: Readonly<LinearFramebufferConfig>;
  private readonly bytes: Uint8Array;
  private readonly bytesPerPixel: number;

  public constructor(config: LinearFramebufferConfig, memory: Uint8Array) {
    if (!config || !memory || !(memory instanceof Uint8Array)) {
      throw new TypeError('Konfigurasi dan memori framebuffer harus tersedia.');
    }
    const { width, height, pitch, bitsPerPixel, channelOrder } = config;
    if (!Number.isSafeInteger(width) || width <= 0 ||
        !Number.isSafeInteger(height) || height <= 0 ||
        !Number.isSafeInteger(pitch) || pitch <= 0 ||
        (bitsPerPixel !== 24 && bitsPerPixel !== 32) ||
        (channelOrder !== 'RGB' && channelOrder !== 'BGR')) {
      throw new RangeError('Mode linear framebuffer tidak valid.');
    }
    const bytesPerPixel = bitsPerPixel / 8;
    if (width > Math.floor(Number.MAX_SAFE_INTEGER / bytesPerPixel) ||
        pitch < width * bytesPerPixel ||
        height > Math.floor(Number.MAX_SAFE_INTEGER / pitch) ||
        memory.byteLength < pitch * height) {
      throw new RangeError('Pitch atau ukuran memori framebuffer tidak mencukupi.');
    }
    this.config = Object.freeze({ ...config });
    this.bytes = memory;
    this.bytesPerPixel = bytesPerPixel;
  }

  public putPixel(x: number, y: number, color: RgbColor): boolean {
    if (!Number.isInteger(x) || !Number.isInteger(y) ||
        x < 0 || y < 0 || x >= this.config.width || y >= this.config.height) {
      return false;
    }
    if (!color || !validByte(color.red) || !validByte(color.green) ||
        !validByte(color.blue) ||
        (color.alpha !== undefined && !validByte(color.alpha))) {
      throw new RangeError('Komponen warna harus berupa bilangan 0–255.');
    }
    const offset = y * this.config.pitch + x * this.bytesPerPixel;
    const first = this.config.channelOrder === 'RGB' ? color.red : color.blue;
    const third = this.config.channelOrder === 'RGB' ? color.blue : color.red;
    this.bytes[offset] = first;
    this.bytes[offset + 1] = color.green;
    this.bytes[offset + 2] = third;
    if (this.bytesPerPixel === 4) this.bytes[offset + 3] = color.alpha ?? 0xFF;
    return true;
  }

  public fillRect(x: number, y: number, width: number, height: number, color: RgbColor): number {
    if (![x, y, width, height].every(Number.isSafeInteger) || width < 0 || height < 0) {
      throw new RangeError('Geometri persegi framebuffer tidak valid.');
    }
    // Validate color even when the rectangle is completely clipped.
    if (!color || !validByte(color.red) || !validByte(color.green) ||
        !validByte(color.blue) ||
        (color.alpha !== undefined && !validByte(color.alpha))) {
      throw new RangeError('Komponen warna harus berupa bilangan 0–255.');
    }
    const left = Math.max(0, x);
    const top = Math.max(0, y);
    const right = Math.min(this.config.width, x + width);
    const bottom = Math.min(this.config.height, y + height);
    if (right <= left || bottom <= top) return 0;
    let written = 0;
    for (let row = top; row < bottom; row++) {
      for (let column = left; column < right; column++) {
        this.putPixel(column, row, color);
        written++;
      }
    }
    return written;
  }

  public clear(color: RgbColor): void {
    this.fillRect(0, 0, this.config.width, this.config.height, color);
  }

  /** Exposes the same backing view for tests or a future HAL adapter. */
  public getMemoryView(): Uint8Array {
    return this.bytes;
  }
}
