import { strict as assert } from 'node:assert';
import { PengelolaDesktop } from '../../src/gui/core/desktop-shell';
import { KompositorDesktop } from '../../src/gui/core/desktop-compositor';
import { PenghubungDesktopKompositor } from '../../src/gui/core/desktop-compositor-bridge';

async function main(): Promise<void> {
  let drawn = 0, keys = 0, pointers = 0, focusEvents = 0;
  const manager = new PengelolaDesktop({ lebar: 1024, tinggi: 768 });
  const compositor = new KompositorDesktop(1024, 768);
  const bridge = new PenghubungDesktopKompositor(manager, compositor, {
    gambarJendela: (_j, damage) => { drawn += damage.length; },
    pointerJendela: () => { pointers++; },
    keyboardJendela: () => { keys++; },
    fokusJendela: () => { focusEvents++; },
  });
  manager.buka({ id: 'editor', judul: 'Editor', lebar: 400, tinggi: 300, posisiX: 20, posisiY: 30 });
  const r1 = await bridge.sinkronkan();
  assert.equal(r1.terdaftar, 1);
  assert.equal(compositor.snapshot().permukaan.length, 1);
  assert.equal(compositor.snapshot().idFokus, 'editor');
  await compositor.arahkanPointer({ jenis: 'tekan', x: 30, y: 40 });
  await compositor.arahkanKeyboard({ jenis: 'tekan', kunci: 'A' });
  assert.equal(pointers, 1);
  assert.equal(keys, 1);
  compositor.invalidasi({ x: 25, y: 35, lebar: 20, tinggi: 20 });
  await compositor.gambarUlang();
  assert.ok(drawn > 0);
  manager.buka({ id: 'browser', judul: 'Browser', lebar: 500, tinggi: 350, posisiX: 100, posisiY: 90, selaluDiAtas: true });
  const r2 = await bridge.sinkronkan();
  assert.equal(r2.terdaftar, 1);
  assert.equal(compositor.snapshot().permukaan.length, 2);
  assert.equal(compositor.snapshot().idFokus, 'browser');
  assert.ok(focusEvents >= 2);
  manager.pindahkan('editor', 70, 80);
  const r3 = await bridge.sinkronkan();
  assert.equal(r3.diperbarui, 2);
  assert.equal(compositor.snapshot().permukaan.find(s => s.id === 'editor')?.batas.x, 70);
  await manager.minimalkan('browser');
  await bridge.sinkronkan();
  assert.equal(compositor.snapshot().permukaan.find(s => s.id === 'browser')?.terlihat, false);
  await manager.tutup('editor');
  const r4 = await bridge.sinkronkan();
  assert.equal(r4.dihapus, 1);
  assert.equal(compositor.snapshot().permukaan.some(s => s.id === 'editor'), false);
  console.log('Phase 227 desktop shell/compositor bridge: 15 assertions passed');
}
void main();