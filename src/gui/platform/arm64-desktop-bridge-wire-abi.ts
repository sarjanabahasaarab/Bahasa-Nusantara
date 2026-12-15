/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Phase 232 — Serializer wire ABI little-endian untuk bridge kompositor ARM64.
 * Record selalu 24 byte; tidak bergantung pada padding struct compiler C.
 */
import {
  BATAS_PERINTAH_BRIDGE_ARM64,
  PerintahGambarNativeARM64,
} from './arm64-native-framebuffer-adapter';

export const VERSI_WIRE_ABI_ARM64 = 1;
export const UKURAN_RECORD_WIRE_ARM64 = 24;

function integer(value: number, min: number, max: number): boolean {
  return Number.isSafeInteger(value) && value >= min && value <= max;
}

export function serialisasiPerintahBridgeARM64(
  commands: readonly PerintahGambarNativeARM64[]
): Uint8Array {
  if (!Array.isArray(commands) || commands.length > BATAS_PERINTAH_BRIDGE_ARM64) {
    throw new RangeError('Jumlah perintah melebihi batas ABI 4096.');
  }
  const bytes = new Uint8Array(commands.length * UKURAN_RECORD_WIRE_ARM64);
  const view = new DataView(bytes.buffer);
  commands.forEach((command, index) => {
    const offset = index * UKURAN_RECORD_WIRE_ARM64;
    if (!command || !integer(command.x, -2147483648, 2147483647) ||
        !integer(command.y, -2147483648, 2147483647) ||
        ![command.red, command.green, command.blue, command.alpha].every((v) => integer(v, 0, 255))) {
      throw new RangeError('Koordinat atau kanal warna di luar rentang ABI.');
    }
    let kind: number;
    let width = 0;
    let height = 0;
    if (command.kind === 'pixel') {
      if (command.x < 0 || command.y < 0) throw new RangeError('Koordinat piksel harus tidak negatif.');
      kind = 1;
    } else if (command.kind === 'fill-rect') {
      if (!integer(command.width, 1, 0xffffffff) || !integer(command.height, 1, 0xffffffff)) {
        throw new RangeError('Ukuran persegi harus bilangan bulat positif 32-bit.');
      }
      kind = 2;
      width = command.width;
      height = command.height;
    } else {
      throw new RangeError('Jenis perintah ABI tidak dikenal.');
    }
    view.setUint32(offset, kind, true);
    view.setInt32(offset + 4, command.x, true);
    view.setInt32(offset + 8, command.y, true);
    view.setUint32(offset + 12, width, true);
    view.setUint32(offset + 16, height, true);
    view.setUint8(offset + 20, command.red);
    view.setUint8(offset + 21, command.green);
    view.setUint8(offset + 22, command.blue);
    view.setUint8(offset + 23, command.alpha);
  });
  return bytes;
}
