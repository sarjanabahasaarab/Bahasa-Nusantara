import { strict as assert } from 'node:assert';
import { KanvasFramebuffer } from '../../src/gui/render/framebuffer';
import { RendererKompositorFramebufferDesktop } from '../../src/gui/render/desktop-compositor-renderer';
import { OpsiPenghubungDesktop } from '../../src/gui/core/desktop-compositor-bridge';
import { JendelaGUI } from '../../src/gui/core/window';
import {
  BackendFramebufferLinearDesktop,
  BackendFramebufferTidakTersedia,
} from '../../src/gui/render/desktop-framebuffer-backend';

async function main(): Promise<void> {
  const flushes: Array<{ x: number; y: number; lebar: number; tinggi: number }> = [];
  const target = {
    lebar: 4, tinggi: 3, strideByte: 20, format: 'rgba8888' as const,
    buffer: new Uint8Array(60),
    flush: (damage: readonly { x: number; y: number; lebar: number; tinggi: number }[]) => { flushes.push(...damage); },
  };
  const backend = new BackendFramebufferLinearDesktop(target);
  const sumber = new KanvasFramebuffer(3, 2, '#ff0000');
  const hasil = await backend.tampilkan(sumber, 1, 1, [{ x: 1, y: 1, lebar: 2, tinggi: 1 }]);
  assert.equal(hasil.berhasil, true);
  assert.equal(hasil.pikselDitulis, 2);
  assert.deepEqual(target.buffer.slice(24, 32), new Uint8Array([255, 0, 0, 255, 255, 0, 0, 255]));
  assert.equal(target.buffer[20], 0, 'Piksel di luar damage tidak boleh berubah');
  assert.equal(target.buffer[36], 0, 'Padding stride tidak boleh tertimpa');
  assert.equal(flushes.length, 1);
  assert.deepEqual(backend.statistik(), { frame: 1, pikselDitulis: 2 });

  const bgrTarget = { lebar: 1, tinggi: 1, strideByte: 4, format: 'bgra8888' as const, buffer: new Uint8Array(4) };
  const bgr = new BackendFramebufferLinearDesktop(bgrTarget);
  await bgr.tampilkan(new KanvasFramebuffer(1, 1, '#123456'), 0, 0, [{ x: 0, y: 0, lebar: 1, tinggi: 1 }]);
  assert.deepEqual([...bgrTarget.buffer], [0x56, 0x34, 0x12, 255]);

  const xTarget = { lebar: 1, tinggi: 1, strideByte: 4, format: 'rgbx8888' as const, buffer: new Uint8Array(4) };
  await new BackendFramebufferLinearDesktop(xTarget).tampilkan(
    new KanvasFramebuffer(1, 1, '#abcdef'), 0, 0, [{ x: 0, y: 0, lebar: 1, tinggi: 1 }]
  );
  assert.equal(xTarget.buffer[3], 255, 'Byte X harus deterministik 255');

  const clipped = await backend.tampilkan(sumber, -2, -1, [{ x: -3, y: -2, lebar: 5, tinggi: 4 }]);
  assert.equal(clipped.pikselDitulis, 1, 'Area harus dipotong terhadap layar dan posisi sumber');

  assert.throws(() => new BackendFramebufferLinearDesktop({
    lebar: 4, tinggi: 3, strideByte: 15, format: 'rgba8888', buffer: new Uint8Array(45),
  }), /Stride/);
  assert.throws(() => new BackendFramebufferLinearDesktop({
    lebar: 4, tinggi: 3, strideByte: 16, format: 'rgba8888', buffer: new Uint8Array(47),
  }), /Buffer/);
  assert.throws(() => new BackendFramebufferLinearDesktop({
    lebar: 1.5, tinggi: 3, strideByte: 8, format: 'rgba8888', buffer: new Uint8Array(24),
  }), /Dimensi/);

  const renderer = new RendererKompositorFramebufferDesktop(backend);
  const callbackGambar: OpsiPenghubungDesktop['gambarJendela'] = (jendela, damage) => renderer.gambarJendela(jendela, damage);
  assert.equal(typeof callbackGambar, 'function', 'Renderer harus kompatibel dengan callback bridge compositor');
  const jendelaTipe: JendelaGUI | null = null;
  assert.equal(jendelaTipe, null);

  const unavailable = new BackendFramebufferTidakTersedia();
  const skipped = await unavailable.tampilkan(sumber, 0, 0, [{ x: 0, y: 0, lebar: 1, tinggi: 1 }]);
  assert.equal(skipped.berhasil, false);
  assert.equal(skipped.alasan, 'BACKEND_TIDAK_TERSEDIA');
  assert.equal(skipped.pikselDitulis, 0);

  console.log('Phase 228 desktop framebuffer backend: 17 assertions passed');
}
void main();
