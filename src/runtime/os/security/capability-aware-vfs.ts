/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Adapter VFS yang mengikat operasi ke identitas scheduler dan capability proses.
 * Enforcement ini berada pada runtime TypeScript, bukan kernel ARM64 native.
 */
import type { DirectoryEntry, FileDescriptor, FileMetadata, FileMode } from '../filesystem/types.js';
import { VirtualFileSystem } from '../filesystem/vfs.js';
import { ProcessManager } from '../process/manager.js';
import type { ProcessCapability } from './process-capabilities.js';
import type { SyscallFileOperations } from '../syscall/types.js';

interface DescriptorRecord { readonly path: string; readonly mode: FileMode; readonly processGeneration: string; }

const BATAS_JALUR_BERKAS = 4096;
const BATAS_OPERASI_BERKAS = 1024 * 1024;

function canonicalPath(path: string): string | null {
  if (typeof path !== 'string' || path.length === 0 || !path.startsWith('/') || path.includes('\\') || path.includes('\0')) return null;
  if (new TextEncoder().encode(path).byteLength > BATAS_JALUR_BERKAS) return null;
  if (/[\\u0000-\\u001F\\u007F]/u.test(path)) return null;
  for (const segment of path.split('/')) {
    if (new TextEncoder().encode(segment).byteLength > 255) return null;
  }
  const parts: string[] = [];
  for (const part of path.split('/')) {
    if (!part || part === '.') continue;
    if (part === '..') return null;
    parts.push(part);
  }
  return '/' + parts.join('/');
}
function parentPath(path: string): string {
  const index = path.lastIndexOf('/');
  return index <= 0 ? '/' : path.slice(0, index);
}

/** PID selalu dibaca dari provider scheduler; tidak ada argumen PID pengguna. */
export class CapabilityAwareVfs {
  private readonly descriptors = new Map<number, Map<FileDescriptor, DescriptorRecord>>();
  private readonly unregisterExitHook: () => void;
  private readonly unregisterSyscallProvider: () => void;
  constructor(private readonly vfs: VirtualFileSystem, private readonly processes: ProcessManager) {
    this.unregisterExitHook = this.processes.register_process_exit_hook((pid) => {
      this.releaseProcess(pid);
    });
    this.unregisterSyscallProvider = this.processes.register_syscall_file_operations_provider((pid) => {
      if (this.processes.get_current_process_id() !== pid) return null;
      const generation = this.processes.get_process_generation(pid);
      return generation ? this.asSyscallFileOperations(pid, generation) : null;
    });
  }

  private releaseProcess(processId: number): number {
    const closed = this.vfs.closeAllForProcess(processId);
    this.descriptors.delete(processId);
    return closed;
  }

  /** Backend syscall yang tetap mengambil PID dari provider scheduler tepercaya.
   * Descriptor tetap dikelola adapter ini dan terikat pada generasi proses pembuka.
   */
  asSyscallFileOperations(expectedPid?: number, expectedGeneration?: string): SyscallFileOperations {
    // Snapshot identity when the backend is created. An old syscall context
    // must not regain access if the scheduler later reuses the same numeric PID.
    const pid = expectedPid ?? this.context();
    const generation = expectedGeneration ?? (pid === null ? null : this.processes.get_process_generation(pid));
    const valid = (): boolean =>
      pid !== null &&
      generation !== null &&
      this.context() === pid &&
      this.processes.is_process_generation_active(pid, generation);
    return {
      open: (path, mode) => valid() ? this.open(path, mode) : -1,
      read: (fd, length) => valid() ? this.read(fd, length) : null,
      write: (fd, data) => valid() ? this.write(fd, data) : -1,
      close: (fd) => valid() ? this.close(fd) : false,
    };
  }

  /** Lepaskan hook saat adapter tidak lagi digunakan. */
  dispose(): void {
    this.unregisterExitHook();
    this.unregisterSyscallProvider();
  }

  private context(): number | null {
    const pid = this.processes.get_current_process_id();
    return pid !== null && Number.isSafeInteger(pid) && pid >= 0 ? pid : null;
  }
  private descriptor(pid: number, fd: FileDescriptor): DescriptorRecord | undefined {
    const record = this.descriptors.get(pid)?.get(fd);
    if (!record || !this.processes.is_process_generation_active(pid, record.processGeneration)) return undefined;
    return record;
  }

  private allowed(pid: number, capability: ProcessCapability, path: string): boolean {
    return this.processes.has_capability(pid, capability, path);
  }
  private canTraverseParent(pid: number, path: string): boolean {
    return this.allowed(pid, 'filesystem.traverse', parentPath(path));
  }

  open(path: string, mode: FileMode = 'r'): FileDescriptor {
    const pid = this.context(), canonical = canonicalPath(path);
    if (pid === null || canonical === null ||
        (mode !== 'r' && mode !== 'w' && mode !== 'rw' && mode !== 'a') ||
        !this.canTraverseParent(pid, canonical)) return -1;
    const exists = this.vfs.stat(canonical) !== null;
    if (mode === 'r') {
      if (!exists || !this.allowed(pid, 'filesystem.read', canonical)) return -1;
    } else {
      if (!this.allowed(pid, 'filesystem.write', canonical)) return -1;
      // VFS permits reads from both "rw" and append ("a") handles.
      // Do not let a write-only grant silently authorize a readable descriptor.
      if ((mode === 'rw' || mode === 'a') && !this.allowed(pid, 'filesystem.read', canonical)) return -1;
      if (!exists && !this.allowed(pid, 'filesystem.create', canonical)) return -1;
    }
    const processGeneration = this.processes.get_process_generation(pid);
    if (!processGeneration) return -1;
    const fd = this.vfs.openForProcess(pid, canonical, mode);
    if (fd < 0) return -1;
    let table = this.descriptors.get(pid);
    if (!table) { table = new Map(); this.descriptors.set(pid, table); }
    table.set(fd, { path: canonical, mode, processGeneration });
    return fd;
  }

  read(fd: FileDescriptor, length: number): Uint8Array | null {
    if (!Number.isSafeInteger(length) || length < 0 || length > BATAS_OPERASI_BERKAS) return null;
    const pid = this.context(), record = pid === null ? undefined : this.descriptor(pid, fd);
    if (pid === null || !record || record.mode === 'w' ||
        !this.canTraverseParent(pid, record.path) ||
        !this.allowed(pid, 'filesystem.read', record.path)) return null;
    return this.vfs.readForProcess(pid, fd, length);
  }
  write(fd: FileDescriptor, data: Uint8Array): number {
    if (!(data instanceof Uint8Array) || data.byteLength > BATAS_OPERASI_BERKAS) return -1;
    const pid = this.context(), record = pid === null ? undefined : this.descriptor(pid, fd);
    if (pid === null || !record || record.mode === 'r' ||
        !this.canTraverseParent(pid, record.path) ||
        !this.allowed(pid, 'filesystem.write', record.path)) return -1;
    return this.vfs.writeForProcess(pid, fd, data);
  }
  seek(fd: FileDescriptor, offset: number, whence: 'set' | 'cur' | 'end'): number {
    if (!Number.isSafeInteger(offset) || !['set', 'cur', 'end'].includes(whence)) return -1;
    const pid = this.context(), record = pid === null ? undefined : this.descriptor(pid, fd);
    if (pid === null || !record) return -1;
    const capability = record.mode === 'r' ? 'filesystem.read' : 'filesystem.write';
    if (!this.canTraverseParent(pid, record.path) || !this.allowed(pid, capability, record.path)) return -1;
    return this.vfs.seekForProcess(pid, fd, offset, whence);
  }
  close(fd: FileDescriptor): boolean {
    const pid = this.context();
    if (pid === null) return false;
    const table = this.descriptors.get(pid);
    if (!table || !this.descriptor(pid, fd)) return false;
    const closed = this.vfs.closeForProcess(pid, fd);
    if (closed) table.delete(fd);
    if (table.size === 0) this.descriptors.delete(pid);
    return closed;
  }

  mkdir(path: string): boolean {
    const pid = this.context(), canonical = canonicalPath(path);
    if (pid === null || canonical === null || canonical === '/' ||
        !this.canTraverseParent(pid, canonical) ||
        !this.allowed(pid, 'filesystem.create', canonical) ||
        this.vfs.stat(canonical) !== null) return false;
    return this.vfs.mkdir(canonical);
  }
  unlink(path: string): boolean {
    const pid = this.context(), canonical = canonicalPath(path);
    if (pid === null || canonical === null || canonical === '/' ||
        !this.canTraverseParent(pid, canonical) ||
        !this.allowed(pid, 'filesystem.delete', canonical)) return false;
    return this.vfs.unlink(canonical);
  }
  rename(sourcePath: string, destinationPath: string): boolean {
    const pid = this.context(), source = canonicalPath(sourcePath), destination = canonicalPath(destinationPath);
    if (pid === null || source === null || destination === null || source === '/' || destination === '/' ||
        !this.canTraverseParent(pid, source) || !this.canTraverseParent(pid, destination) ||
        !this.allowed(pid, 'filesystem.move', source) || !this.allowed(pid, 'filesystem.move', destination) ||
        this.vfs.stat(destination) !== null) return false;
    return this.vfs.rename(source, destination);
  }
  stat(path: string): FileMetadata | null {
    const pid = this.context(), canonical = canonicalPath(path);
    if (pid === null || canonical === null || !this.canTraverseParent(pid, canonical) ||
        !this.allowed(pid, 'filesystem.read', canonical)) return null;
    return this.vfs.stat(canonical);
  }
  readdir(path: string): DirectoryEntry[] | null {
    const pid = this.context(), canonical = canonicalPath(path);
    if (pid === null || canonical === null ||
        !this.allowed(pid, 'filesystem.traverse', canonical) ||
        !this.allowed(pid, 'filesystem.read', canonical)) return null;
    return this.vfs.readdir(canonical);
  }

  /** Hanya konteks kernel PID 0 yang dapat membersihkan descriptor proses lain. */
  cleanupProcess(processId: number): number {
    if (this.context() !== 0 || !Number.isSafeInteger(processId) || processId < 0) return 0;
    return this.releaseProcess(processId);
  }
}
