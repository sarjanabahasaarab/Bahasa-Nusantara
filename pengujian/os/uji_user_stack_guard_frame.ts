/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Regresi alokasi guard page dan initial frame UserStack.
 */
import assert from 'node:assert/strict';
import { UserStack } from '../../src/runtime/os/process/user-stack.js';
import { AddressSpace, UserRegionType } from '../../src/runtime/os/memory/address-space.js';
import { PagePermissions, PAGE_SIZE } from '../../src/runtime/os/memory/types.js';
import { PhysicalMemoryManager } from '../../src/runtime/os/memory/physical-memory.js';

const writes: Array<{ address: bigint; bytes: Uint8Array }> = [];
const writer = (address: bigint, bytes: Uint8Array): boolean => {
  writes.push({ address, bytes: new Uint8Array(bytes) });
  return true;
};
const space = new AddressSpace();
const stack = new UserStack(space, { writeMemory: writer });

assert.notEqual(space.translate(stack.stackBottom), null);
assert.equal(space.translate(stack.guardPageAddress), null,
  'guard page aktif harus tetap tidak terpetakan');
assert.equal(space.getRegion('user_stack')?.type, UserRegionType.STACK);
assert.equal(stack.isRspValid(stack.stackBottom), true);
assert.equal(stack.isRspValid(stack.stackTop), false);
assert.equal(stack.isRspValid(stack.stackBottom - 8n), false);

const rsp = stack.setupInitialFrame(
  ['app.elf', '--mode', 'aman'],
  ['LANG=id_ID.UTF-8', 'OS=NUSANTARA']
);
assert.equal(rsp % 16n, 0n, 'RSP awal harus selaras 16 byte');
assert.equal(stack.isRspValid(rsp), true);

function readVirtual(address: bigint, length: number): Uint8Array {
  const output = new Uint8Array(length);
  for (let i = 0; i < length; i++) {
    const current = address + BigInt(i);
    const write = writes.find(item =>
      current >= item.address && current < item.address + BigInt(item.bytes.length)
    );
    assert.ok(write, `byte virtual 0x${current.toString(16)} belum ditulis`);
    output[i] = write.bytes[Number(current - write.address)];
  }
  return output;
}
function readWord(address: bigint): bigint {
  return new DataView(readVirtual(address, 8).buffer).getBigUint64(0, true);
}
function readCString(address: bigint): string {
  const bytes: number[] = [];
  for (let i = 0; i < 32768; i++) {
    const value = readVirtual(address + BigInt(i), 1)[0];
    if (value === 0) return new TextDecoder().decode(new Uint8Array(bytes));
    bytes.push(value);
  }
  throw new Error('String stack tidak memiliki terminator NUL.');
}

assert.equal(readWord(rsp), 3n, 'argc ditulis ke stack');
const argv0 = readWord(rsp + 8n);
const argv1 = readWord(rsp + 16n);
const argv2 = readWord(rsp + 24n);
assert.equal(readWord(rsp + 32n), 0n, 'argv diakhiri NULL');
const env0 = readWord(rsp + 40n);
const env1 = readWord(rsp + 48n);
assert.equal(readWord(rsp + 56n), 0n, 'envp diakhiri NULL');
assert.deepEqual([readCString(argv0), readCString(argv1), readCString(argv2)],
  ['app.elf', '--mode', 'aman']);
assert.deepEqual([readCString(env0), readCString(env1)],
  ['LANG=id_ID.UTF-8', 'OS=NUSANTARA']);

assert.throws(() => new UserStack(new AddressSpace(), {
  stackSizeBytes: PAGE_SIZE + 1,
  writeMemory: writer,
}), /kelipatan halaman/);
assert.throws(() => new UserStack(new AddressSpace(), {
  stackSizeBytes: UserStack.MAX_STACK_SIZE + PAGE_SIZE,
  writeMemory: writer,
}), /4 KiB–8 MiB/);
assert.throws(() => new UserStack(new AddressSpace(), {
  stackTop: 0x0000_7FFF_FFFF_0001n,
  writeMemory: writer,
}), /selaras 16 byte/);

const noGuardSpace = new AddressSpace();
const noGuardStack = new UserStack(noGuardSpace, {
  hasGuardPage: false,
  writeMemory: writer,
});
assert.notEqual(noGuardSpace.translate(noGuardStack.guardPageAddress), null,
  'ketika guard dinonaktifkan, halaman bawah stack ikut dipetakan');

const simulatedStack = new UserStack(new AddressSpace());
const simulatedRsp = simulatedStack.setupInitialFrame(['simulasi'], []);
assert.equal(new DataView(simulatedStack.readStackImage(simulatedRsp, 16)!.buffer).getBigUint64(0, true), 1n,
  'mode simulasi juga harus menulis argc ke snapshot stack');

const overlapSpace = new AddressSpace();
overlapSpace.addRegion({
  id: 'existing-stack-neighbor',
  type: UserRegionType.DATA,
  virtualAddress: UserStack.DEFAULT_STACK_TOP - BigInt(UserStack.DEFAULT_STACK_SIZE),
  sizeBytes: PAGE_SIZE,
  permissions: PagePermissions.USER_READ_WRITE,
  isShared: false,
  name: 'existing',
});
assert.throws(() => new UserStack(overlapSpace, { writeMemory: writer }), /bertumpuk/);
assert.throws(() => new UserStack(new AddressSpace(new PhysicalMemoryManager(2 * PAGE_SIZE)), {
  stackSizeBytes: 3 * PAGE_SIZE,
  writeMemory: writer,
}), /Memori fisik tidak cukup/);
const limitedPmm = new PhysicalMemoryManager(2 * PAGE_SIZE);
assert.throws(() => new UserStack(new AddressSpace(limitedPmm), {
  stackSizeBytes: 3 * PAGE_SIZE,
  writeMemory: writer,
}), /Memori fisik tidak cukup/);
assert.equal(limitedPmm.getFreeFrameCount(), 2,
  'frame yang sempat dialokasikan harus dikembalikan ketika alokasi stack gagal');

console.log('[LULUS] Uji UserStack guard page dan initial frame selesai.');
