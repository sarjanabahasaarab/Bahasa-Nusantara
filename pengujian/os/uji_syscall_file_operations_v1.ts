import assert from 'node:assert/strict';
import { SyscallDispatcher } from '../../src/runtime/os/syscall/syscall-dispatcher.js';
import { SyscallTable } from '../../src/runtime/os/syscall/syscall-table.js';
import { SyscallNumber } from '../../src/runtime/os/syscall/syscall-numbers.js';
import type { SyscallContext } from '../../src/runtime/os/syscall/types.js';
import { ProcessManager } from '../../src/runtime/os/process/manager.js';
import { CapabilityAwareVfs } from '../../src/runtime/os/security/capability-aware-vfs.js';
import { VirtualFileSystem } from '../../src/runtime/os/filesystem/vfs.js';
import { RamFS } from '../../src/runtime/os/filesystem/ramfs.js';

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
      for (const [base, data] of memory) {
        const offset = Number(address - base);
        if (offset >= 0 && offset < data.length) return data.slice(offset, offset + length);
      }
      return null;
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

/* Integrasi adapter VFS nyata: FD harus mengikuti PID/generasi dari scheduler. */
let currentPid = 0;
const manager = new ProcessManager(() => currentPid);
const app = manager.process_create('syscall-vfs-integration');
assert.equal(manager.process_start(app.pid), true);
const vfs = new VirtualFileSystem();
assert.equal(vfs.mount('/', new RamFS()), true);
const seedFd = vfs.open('/catatan.txt', 'w');
assert.ok(seedFd >= 0);
assert.equal(vfs.write(seedFd, new TextEncoder().encode('isi awal')), 8);
assert.equal(vfs.close(seedFd), true);
const secureVfs = new CapabilityAwareVfs(vfs, manager);
assert.equal(manager.grant_capability(app.pid, 'filesystem.traverse', '/'), true);
assert.equal(manager.grant_capability(app.pid, 'filesystem.read', '/catatan.txt'), true);
assert.equal(manager.grant_capability(app.pid, 'filesystem.write', '/catatan.txt'), true);
currentPid = app.pid;
const actualMemory = new Map<bigint, Uint8Array>([
  [0x4000n, new TextEncoder().encode('/catatan.txt\0')],
  [0x5000n, new TextEncoder().encode('diubah')],
]);
const actualContext: SyscallContext = {
  callingProcessId: app.pid,
  callingThreadId: app.getAllThreads()[0]!.tid,
  isKernelCaller: true,
  userMemory: {
    copyFromUser(address, length) {
      for (const [base, bytes] of actualMemory) {
        const offset = Number(address - base);
        if (offset >= 0 && offset < bytes.length) return bytes.slice(offset, offset + length);
      }
      return null;
    },
    copyToUser(address, bytes) {
      actualMemory.set(address, bytes.slice());
      return true;
    },
  },
  fileOperations: secureVfs.asSyscallFileOperations(),
};
const writeFd = await dispatcher.dispatch(SyscallNumber.FILE_OPEN, [0x4000n, 2n], actualContext);
assert.ok(writeFd >= 3n);
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_WRITE, [writeFd, 0x5000n, 6n], actualContext), 6n);
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_CLOSE, [writeFd], actualContext), 0n);
const readFd = await dispatcher.dispatch(SyscallNumber.FILE_OPEN, [0x4000n, 0n], actualContext);
assert.ok(readFd >= 3n);
const out = new Uint8Array(16);
actualMemory.set(0x6000n, out);
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_READ, [readFd, 0x6000n, 16n], actualContext), 8n);
assert.equal(new TextDecoder().decode(actualMemory.get(0x6000n)), 'diubahal');
currentPid = 0;
manager.process_exit(app.pid, 0);
currentPid = app.pid;
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_READ, [readFd, 0x6000n, 1n], actualContext), -9n);
assert.equal(await dispatcher.dispatch(SyscallNumber.FILE_CLOSE, [readFd], actualContext), -9n);
secureVfs.dispose();
console.log('[LULUS] Fase 524: syscall berkas terhubung ke CapabilityAwareVfs dan descriptor dicabut saat proses exit.');
