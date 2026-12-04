import { strict as assert } from 'node:assert';
import {
  FORMAT_PIKSEL_ANDROID_NATIVE,
  PenghubungKompositorAndroidNative,
} from '../../src/gui/platform/android-native-compositor-bridge';

const captured: { value: { base64: string; width: number; height: number; stride: number; format: number } | null } = { value: null };
const host = {
  isAvailable: () => true,
  executeWireBatch: (base64: string, width: number, height: number, stride: number, format: number) => {
    captured.value = { base64, width, height, stride, format };
    return JSON.stringify({ berhasil: true, status: 0, perintahDiproses: 1, pikselDitulis: 1 });
  },
};
const bridge = new PenghubungKompositorAndroidNative(host);
assert.equal(bridge.tersedia(), true);
const result = bridge.jalankan([
  { kind: 'pixel', x: 1, y: 2, red: 255, green: 128, blue: 64, alpha: 255 },
], 16, 9, 64, FORMAT_PIKSEL_ANDROID_NATIVE.A8R8G8B8);
assert.equal(result.berhasil, true);
assert.equal(result.perintahDiproses, 1);
assert.ok(captured.value !== null);
assert.equal(captured.value?.base64.length, 32);
assert.match(captured.value?.base64 ?? '', /^[A-Za-z0-9+/]{32}$/);
assert.deepEqual(
  { width: captured.value?.width, height: captured.value?.height, stride: captured.value?.stride, format: captured.value?.format },
  { width: 16, height: 9, stride: 64, format: 1 },
);
assert.equal(new PenghubungKompositorAndroidNative(null).tersedia(), false);
assert.equal(new PenghubungKompositorAndroidNative(null).jalankan([], 1, 1, 4).berhasil, false);
assert.throws(() => bridge.jalankan([], 0, 1, 4), /tidak valid/);
console.log('Phase 237 Android native compositor bridge: 10 assertions passed');
