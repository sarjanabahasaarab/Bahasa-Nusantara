import assert from 'node:assert/strict';
import { ProcessManager } from '../../src/runtime/os/process/manager.js';
import { Process } from '../../src/runtime/os/process/process.js';
import { CapabilityAwareVfs } from '../../src/runtime/os/security/capability-aware-vfs.js';
import { VirtualFileSystem } from '../../src/runtime/os/filesystem/vfs.js';
import { RamFS } from '../../src/runtime/os/filesystem/ramfs.js';

let currentPid = 0;
const manager = new ProcessManager(() => currentPid);
const app = manager.process_create('fase525-app');
const other = manager.process_create('fase525-other');
assert.equal(manager.process_start(app.pid), true);
assert.equal(manager.process_start(other.pid), true);

const vfs = new VirtualFileSystem();
assert.equal(vfs.mount('/', new RamFS()), true);
const seed = vfs.open('/catatan.txt', 'w');
assert.ok(seed >= 0);
assert.equal(vfs.write(seed, new TextEncoder().encode('NUSANTARA')), 9);
assert.equal(vfs.close(seed), true);

const secure = new CapabilityAwareVfs(vfs, manager);
for (const pid of [app.pid, other.pid]) {
  assert.equal(manager.grant_capability(pid, 'filesystem.traverse', '/'), true);
  assert.equal(manager.grant_capability(pid, 'filesystem.read', '/catatan.txt'), true);
  assert.equal(manager.grant_capability(pid, 'filesystem.write', '/catatan.txt'), true);
}

// Hanya konteks PID yang sedang aktif menurut provider scheduler memperoleh backend.
currentPid = app.pid;
const appContext = manager.createSyscallContext(app.pid, app.getAllThreads()[0]!.tid);
assert.ok(appContext?.fileOperations, 'backend otomatis dipasang pada konteks aktif');
const fd = appContext.fileOperations.open('/catatan.txt', 'r');
assert.ok(fd >= 0);

// Konteks proses lain tidak boleh memperoleh backend saat scheduler masih menjalankan app.
const otherContextWhileAppRuns = manager.createSyscallContext(other.pid, other.getAllThreads()[0]!.tid);
assert.ok(otherContextWhileAppRuns);
assert.equal(otherContextWhileAppRuns.fileOperations, undefined);

// Saat scheduler berpindah, operasi menggunakan namespace descriptor milik proses lain.
currentPid = other.pid;
const otherContext = manager.createSyscallContext(other.pid, other.getAllThreads()[0]!.tid);
assert.ok(otherContext?.fileOperations);
assert.equal(otherContext.fileOperations.read(fd, 9), null, 'FD proses pertama tidak boleh dibaca proses kedua');

// Kembali ke pemilik FD: operasi berhasil.
currentPid = app.pid;
assert.equal(new TextDecoder().decode(appContext.fileOperations.read(fd, 9)!), 'NUSANTARA');

// Setelah proses keluar, konteks dan descriptor lama tidak lagi berwenang.
currentPid = 0;
manager.process_exit(app.pid, 0);
currentPid = app.pid;
assert.equal(appContext.fileOperations.read(fd, 1), null);
assert.equal(appContext.fileOperations.close(fd), false);

// Simulasikan penggunaan ulang PID setelah proses lama berakhir.
// Konteks syscall lama tidak boleh memperoleh akses ke FD baru milik generasi baru.
Process.resetPidCounter();
currentPid = 0;
const replacementProcess = manager.process_create('fase526-pid-reuse');
assert.equal(replacementProcess.pid, app.pid, 'fixture harus menggunakan ulang PID lama');
assert.equal(manager.process_start(replacementProcess.pid), true);
assert.equal(manager.grant_capability(replacementProcess.pid, 'filesystem.traverse', '/'), true);
assert.equal(manager.grant_capability(replacementProcess.pid, 'filesystem.read', '/catatan.txt'), true);
currentPid = replacementProcess.pid;
const replacementContext = manager.createSyscallContext(
  replacementProcess.pid,
  replacementProcess.getAllThreads()[0]!.tid,
);
assert.ok(replacementContext?.fileOperations, 'generasi baru memperoleh backend sendiri');
const replacementFd = replacementContext.fileOperations.open('/catatan.txt', 'r');
assert.ok(replacementFd >= 3);
assert.equal(
  appContext.fileOperations.read(replacementFd, 9),
  null,
  'konteks generasi lama harus tetap ditolak meskipun PID dan nomor FD dipakai ulang',
);
assert.equal(
  new TextDecoder().decode(replacementContext.fileOperations.read(replacementFd, 9)!),
  'NUSANTARA',
  'konteks generasi baru tetap dapat membaca FD miliknya',
);
currentPid = 0;
manager.process_terminate(replacementProcess.pid, 'test-cleanup');
secure.dispose();

console.log('[LULUS] Fase 526: backend syscall terikat pada PID+generasi; konteks lama ditolak setelah PID digunakan ulang.');
