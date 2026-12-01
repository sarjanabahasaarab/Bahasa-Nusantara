/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * PHASE 95 — Validasi mode linear framebuffer dari tag Multiboot2.
 * Tidak memetakan alamat fisik; adapter HAL/kernel native tetap diperlukan.
 */
import type { LinearFramebufferConfig } from '../drivers/linear-framebuffer-surface.js';

export interface Multiboot2RgbFramebufferTag {
  address: bigint;
  pitch: number;
  width: number;
  height: number;
  bitsPerPixel: number;
  framebufferType: number;
  redPosition: number;
  redMaskSize: number;
  greenPosition: number;
  greenMaskSize: number;
  bluePosition: number;
  blueMaskSize: number;
}

export interface ValidatedFramebufferMode {
  physicalAddress: bigint;
  byteLength: bigint;
  config: LinearFramebufferConfig;
}

const UINT64_LIMIT = 1n << 64n;

/**
 * Mengubah tag RGB Multiboot2 menjadi konfigurasi surface yang aman.
 * Hanya RGB direct-color 24/32-bit dengan kanal 8-bit standar didukung.
 */
export function validasiModeFramebufferMultiboot2(
  tag: Multiboot2RgbFramebufferTag,
): ValidatedFramebufferMode {
  if (!tag || tag.framebufferType !== 1) {
    throw new RangeError('Framebuffer Multiboot2 harus menggunakan tipe RGB direct-color.');
  }
  if (tag.bitsPerPixel !== 24 && tag.bitsPerPixel !== 32) {
    throw new RangeError('Framebuffer hanya mendukung kedalaman 24 atau 32 bit.');
  }
  if (typeof tag.address !== 'bigint' || tag.address <= 0n ||
      !Number.isSafeInteger(tag.width) || tag.width <= 0 ||
      !Number.isSafeInteger(tag.height) || tag.height <= 0 ||
      !Number.isSafeInteger(tag.pitch) || tag.pitch <= 0) {
    throw new RangeError('Alamat atau dimensi framebuffer tidak valid.');
  }

  const bytesPerPixel = tag.bitsPerPixel / 8;
  if (tag.width > Math.floor(Number.MAX_SAFE_INTEGER / bytesPerPixel)) {
    throw new RangeError('Lebar framebuffer melampaui batas integer aman.');
  }
  const minimumPitch = tag.width * bytesPerPixel;
  if (tag.pitch < minimumPitch || tag.height > Math.floor(Number.MAX_SAFE_INTEGER / tag.pitch)) {
    throw new RangeError('Pitch atau ukuran framebuffer tidak valid.');
  }

  const channels = [
    [tag.redPosition, tag.redMaskSize],
    [tag.greenPosition, tag.greenMaskSize],
    [tag.bluePosition, tag.blueMaskSize],
  ];
  if (channels.some(([position, size]) =>
    !Number.isInteger(position) || !Number.isInteger(size) ||
    size !== 8 || position < 0 || position + size > tag.bitsPerPixel)) {
    throw new RangeError('Kanal RGB harus berupa tiga kanal 8-bit yang valid.');
  }
  const positions = channels.map(([position]) => position).sort((a, b) => a - b);
  if (positions[0] !== 0 || positions[1] !== 8 || positions[2] !== 16) {
    throw new RangeError('Susunan kanal RGB tumpang tindih atau tidak didukung.');
  }

  let channelOrder: LinearFramebufferConfig['channelOrder'];
  if (tag.redPosition === 0 && tag.greenPosition === 8 && tag.bluePosition === 16) {
    channelOrder = 'RGB';
  } else if (tag.bluePosition === 0 && tag.greenPosition === 8 && tag.redPosition === 16) {
    channelOrder = 'BGR';
  } else {
    throw new RangeError('Urutan kanal RGB/BGR tidak didukung oleh driver.');
  }

  const byteLength = BigInt(tag.pitch) * BigInt(tag.height);
  const endExclusive = tag.address + byteLength;
  if (byteLength <= 0n || endExclusive <= tag.address || endExclusive > UINT64_LIMIT) {
    throw new RangeError('Rentang fisik framebuffer melampaui ruang alamat uint64.');
  }

  return {
    physicalAddress: tag.address,
    byteLength,
    config: {
      width: tag.width,
      height: tag.height,
      pitch: tag.pitch,
      bitsPerPixel: tag.bitsPerPixel,
      channelOrder,
    },
  };
}
