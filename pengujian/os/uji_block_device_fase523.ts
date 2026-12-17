import assert from 'node:assert/strict';
import { flushBlockDevice, readBlocks, validateBlockDevice, writeBlocks, type BlockDevice } from '../../src/runtime/os/storage/block-device.js';

class MemoryDisk implements BlockDevice {
  readonly sectorSize = 512 as const;
  readonly capacityBytes = 4096n;
  readonly writable = true;
  readonly bytes = new Uint8Array(Number(this.capacityBytes));
  flushes = 0;
  async read(offset: bigint, length: number): Promise<Uint8Array> {
    return this.bytes.slice(Number(offset), Number(offset) + length);
  }
  async write(offset: bigint, data: Uint8Array): Promise<void> {
    this.bytes.set(data, Number(offset));
  }
  async flush(): Promise<void> { this.flushes += 1; }
}

const disk = new MemoryDisk();
validateBlockDevice(disk);
const payload = new Uint8Array(1024).fill(0x5a);
await writeBlocks(disk, 2n, payload);
assert.deepEqual(await readBlocks(disk, 2n, 2), payload);
await flushBlockDevice(disk);
assert.equal(disk.flushes, 1);

await assert.rejects(() => readBlocks(disk, 8n, 1), /melewati kapasitas/u);
await assert.rejects(() => readBlocks(disk, -1n, 1), /LBA tidak valid/u);
await assert.rejects(() => readBlocks(disk, 0n, 0), /Jumlah sektor tidak valid/u);
await assert.rejects(() => writeBlocks(disk, 0n, new Uint8Array(513)), /sektor penuh/u);
await assert.rejects(() => readBlocks({ ...disk, writable: false, read: async () => new Uint8Array(1) }, 0n, 1), /tidak lengkap/u);
assert.throws(() => validateBlockDevice({ capacityBytes: 4097n, sectorSize: 512, writable: false, read: async (_offset, length) => new Uint8Array(length) }), /kelipatan/u);

const readOnly: BlockDevice = {
  capacityBytes: 4096n, sectorSize: 512, writable: false,
  read: async (_offset, length) => new Uint8Array(length),
};
await assert.rejects(() => writeBlocks(readOnly, 0n, new Uint8Array(512)), /hanya-baca/u);
await flushBlockDevice(readOnly);

console.log('Phase 523: 12 pemeriksaan kontrak perangkat blok lulus.');
