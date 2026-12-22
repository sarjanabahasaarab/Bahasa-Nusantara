import assert from 'node:assert/strict';
import { SyscallDispatcher } from '../../src/runtime/os/syscall/syscall-dispatcher.js';
import { SyscallTable } from '../../src/runtime/os/syscall/syscall-table.js';
import { SyscallNumber } from '../../src/runtime/os/syscall/syscall-numbers.js';
import type { SyscallContext } from '../../src/runtime/os/syscall/types.js';

const files = new Map<number, Uint8Array>();
let nextFd = 10;
let closed = false;
const operations = {
  open(path: string, mode: 'r' | 'w' | 'rw' | 'a') {
    assert.equal(path, '/catatan.txt');
    assert.equal(mode, 'rw');
    const fd = nextFd++;
    files.set(fd, new Uint8Array());
    return fd;
  },
  read(fd: number, length: number) {
    const data = files.get(fd);
    return data ? data.slice(0, length) : null;
  },
  write(fd: number, data: Uint8Array) {
    if (!files.has(fd)) return -1;
    files.set(fd, data.slice());
    return data.length;
  },
  close(fd: number) {
    closed = files.delete(fd);
    return closed;
  },
};
const path = new TextEncoder().encode('/catatan.txt\0');
const memory = new Map<bigint, Uint8Array>([
  [0x1000n, path],
  [0x2000n, new TextEncoder().encode('NUSANTARA')],
]);
const context: SyscallContext = {
  callingProcessId: 42,
  callingThreadId: 7,
  isKernelCaller: true,
  hasCapability: () => true,
  fileOperations: operations,
  userMemory: {
    copyFromUser(address, length) {
      const data = memory.get(address);
      return data ? data.slice(0, length) : null;
    },
    copyToUser(address, data) {
      memory.set(address, data.slice());
      return true;
    },
  },
};
const dispatcher = new SyscallDispatcher(new SyscallTable());
const fd = await dispatcher.dispatch(SyscallNumber.FILE_OPEN, [0x1000n, 2n], context);
assert.equal(fd, 10n);
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_WRITE, [fd, 0x2000n, 9n], context), 9n);
memory.set(0x3000n, new Uint8Array(16));
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_READ, [fd, 0x3000n, 16n], context), 9n);
assert.equal(new TextDecoder().decode(memory.get(0x3000n)), 'NUSANTARA');
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_CLOSE, [fd], context), 0n);
assert.equal(closed, true);
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_CLOSE, [fd], context), -9n);

const withoutBackend: SyscallContext = { ...context, fileOperations: undefined };
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_OPEN, [0x1000n, 2n], withoutBackend), -38n);
console.log('[LULUS] Fase 524: FILE_OPEN/READ/WRITE/CLOSE memakai backend descriptor dan copyin/copyout.');
