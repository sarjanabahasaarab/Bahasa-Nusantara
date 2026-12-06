import { strict as assert } from 'node:assert';
import { KanvasFramebuffer } from '../../src/gui/render/framebuffer';
import { BackendFramebufferKernelDesktop } from '../../src/gui/render/kernel-mapped-framebuffer-backend';
import { MappedFramebuffer, type PhysicalFramebufferMapper } from '../../src/runtime/os/drivers/mapped-framebuffer';
import { validasiModeFramebufferMultiboot2 } from '../../src/runtime/os/boot/multiboot2-framebuffer-mode';

async function main(): Promise<void> {
  const width = 80, height = 60, pitch = width * 4;
  const memory = new Uint8Array(20480);
  let mapCalls = 0, unmapCalls = 0;
  const mapper: PhysicalFramebufferMapper = {
    mapPhysicalRange(_base, length) {
      mapCalls++;
      assert.ok(BigInt(memory.byteLength) >= length);
      return memory;
    },
    unmapPhysicalRange() { unmapCalls++; },
  };
  const mode = validasiModeFramebufferMultiboot2({
    address: 0xE0000000n, pitch, width, height, bitsPerPixel: 32,
    framebufferType: 1, redPosition: 0, redMaskSize: 8,
    greenPosition: 8, greenMaskSize: 8, bluePosition: 16, blueMaskSize: 8,
  });
  const mapped = MappedFramebuffer.buka(mapper, mode);
  const backend = new BackendFramebufferKernelDesktop(mapped);
  assert.equal(backend.status, 'siap');
  assert.equal(mapCalls, 1);

  const source = new KanvasFramebuffer(8, 8, '#c52b3b');
  const result = await backend.tampilkan(source, 0, 0, [{ x: 0, y: 0, lebar: 8, tinggi: 8 }]);
  assert.equal(result.berhasil, true);
  assert.equal(result.pikselDitulis, 64);
  assert.deepEqual([...memory.slice(0, 4)], [0xc5, 0x2b, 0x3b, 0xff],
    'hasil renderer desktop harus masuk ke view framebuffer yang dipetakan');
  assert.ok(memory.some((value, index) => index % 4 === 0 && value === 0xc5));

  mapped.tutup();
  assert.equal(unmapCalls, 1);
  assert.equal(backend.status, 'tidak_tersedia');
  memory.fill(0);
  const afterUnmap = await backend.tampilkan(source, 0, 0, [{ x: 0, y: 0, lebar: 8, tinggi: 8 }]);
  assert.equal(afterUnmap.berhasil, false);
  assert.equal(afterUnmap.alasan, 'BACKEND_TIDAK_TERSEDIA');
  assert.ok(memory.every(value => value === 0), 'backend tidak boleh menulis view setelah unmap');

  const rgb24 = validasiModeFramebufferMultiboot2({
    address: 0xE0000000n, pitch: 80 * 3, width: 80, height: 60, bitsPerPixel: 24,
    framebufferType: 1, redPosition: 0, redMaskSize: 8,
    greenPosition: 8, greenMaskSize: 8, bluePosition: 16, blueMaskSize: 8,
  });
  const memory24 = new Uint8Array(80 * 60 * 3);
  const mapper24: PhysicalFramebufferMapper = {
    mapPhysicalRange() { return memory24; },
    unmapPhysicalRange() {},
  };
  const mapped24 = MappedFramebuffer.buka(mapper24, rgb24);
  assert.throws(() => new BackendFramebufferKernelDesktop(mapped24), /32-bit/);
  mapped24.tutup();

  console.log('Phase 240 kernel-mapped desktop framebuffer bridge: PASS');
}

void main().catch(error => { console.error(error); process.exitCode = 1; });
