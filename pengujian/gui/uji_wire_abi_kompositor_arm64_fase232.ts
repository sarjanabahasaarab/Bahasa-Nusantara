import { strict as assert } from 'node:assert';
import { serialisasiPerintahBridgeARM64, UKURAN_RECORD_WIRE_ARM64, VERSI_WIRE_ABI_ARM64 } from '../../src/gui/platform/arm64-desktop-bridge-wire-abi';

const bytes = serialisasiPerintahBridgeARM64([
  { kind: 'pixel', x: 0x01020304, y: -2, red: 0x11, green: 0x22, blue: 0x33, alpha: 0x44 },
  { kind: 'fill-rect', x: -3, y: 5, width: 0x10203040, height: 7, red: 1, green: 2, blue: 3, alpha: 4 },
]);
assert.equal(VERSI_WIRE_ABI_ARM64, 1);
assert.equal(UKURAN_RECORD_WIRE_ARM64, 24);
assert.equal(bytes.length, 48);
assert.deepEqual([...bytes.slice(0, 24)], [
  1,0,0,0, 4,3,2,1, 254,255,255,255, 0,0,0,0, 0,0,0,0, 0x11,0x22,0x33,0x44,
]);
assert.deepEqual([...bytes.slice(24, 48)], [
  2,0,0,0, 253,255,255,255, 5,0,0,0, 0x40,0x30,0x20,0x10, 7,0,0,0, 1,2,3,4,
]);
assert.throws(() => serialisasiPerintahBridgeARM64([
  { kind: 'pixel', x: -1, y: 0, red: 0, green: 0, blue: 0, alpha: 0 },
]), /tidak negatif/);
assert.throws(() => serialisasiPerintahBridgeARM64([
  { kind: 'fill-rect', x: 0, y: 0, width: 0, height: 1, red: 0, green: 0, blue: 0, alpha: 0 },
]), /Ukuran/);
assert.throws(() => serialisasiPerintahBridgeARM64([
  { kind: 'pixel', x: 0, y: 0, red: 256, green: 0, blue: 0, alpha: 0 },
]), /rentang/);
console.log('Phase 232 ARM64 wire ABI TypeScript: 7 assertions passed');
