/**
 * VirtualFileSystem (VFS) - Abstraksi Sistem Berkas Kernel Nusantara.
 */

import {
  DirectoryEntry,
  FileDescriptor,
  FileMetadata,
  FileMode,
  FileType,
  IFileSystem,
  OpenFileHandle,
} from './types.js';

const BATAS_JALUR_VFS = 4096;
const BATAS_SEGMEN_VFS = 255;
const BATAS_OPERASI_VFS = 1024 * 1024;

export interface MountPoint {
  prefix: string;
  fs: IFileSystem;
}

export class VirtualFileSystem {
  private mounts: MountPoint[] = [];
  // Descriptor namespace is private to each trusted process identity.
  private openFiles: Map<number, Map<FileDescriptor, OpenFileHandle>> = new Map();
  private nextFd: Map<number, FileDescriptor> = new Map();

  private validProcessId(processId: number): boolean {
    return Number.isSafeInteger(processId) && processId >= 0;
  }

  private handlesFor(processId: number, create = false): Map<FileDescriptor, OpenFileHandle> | null {
    if (!this.validProcessId(processId)) return null;
    let handles = this.openFiles.get(processId);
    if (!handles && create) {
      handles = new Map<FileDescriptor, OpenFileHandle>();
      this.openFiles.set(processId, handles);
      this.nextFd.set(processId, 3);
    }
    return handles ?? null;
  }

  constructor() {}

  /**
   * Daftarkan (mount) sistem berkas ke path tertentu.
   */
  mount(prefix: string, fs: IFileSystem): boolean {
    if (!this.isSafeAbsolutePath(prefix)) return false;
    const norm = this.normalize(prefix);
    // Cek apakah sudah terdaftar
    const existing = this.mounts.find((m) => m.prefix === norm);
    if (existing) return false;

    if (!fs.isMounted()) {
      fs.mount();
    }
    this.mounts.push({ prefix: norm, fs });
    // Urutkan mount points berdasarkan panjang prefix terbalik (longest match first)
    this.mounts.sort((a, b) => b.prefix.length - a.prefix.length);
    return true;
  }

  unmount(prefix: string): boolean {
    const norm = this.normalize(prefix);
    const idx = this.mounts.findIndex((m) => m.prefix === norm);
    if (idx === -1) return false;

    const target = this.mounts[idx];
    // Jangan lepaskan filesystem selama descriptor dari proses mana pun masih aktif.
    if (this.hasOpenHandlesForFileSystem(target.fs)) return false;

    this.mounts.splice(idx, 1);
    // Satu instance filesystem dapat dipasang pada beberapa prefix. Lepaskan
    // backend hanya setelah referensi mount terakhir dihapus.
    if (!this.mounts.some((mount) => mount.fs === target.fs)) {
      target.fs.unmount();
    }
    return true;
  }

  getMounts(): readonly MountPoint[] {
    return [...this.mounts];
  }

  /** Validasi ketat pada batas filesystem sebelum normalisasi apa pun. */
  private isSafeAbsolutePath(path: unknown): path is string {
    if (typeof path !== 'string' || path.length === 0 || !path.startsWith('/') || path.includes('\\')) return false;
    const encoder = new TextEncoder();
    if (encoder.encode(path).byteLength > BATAS_JALUR_VFS || /[\u0000-\u001F\u007F]/u.test(path)) return false;
    for (const segment of path.split('/')) {
      if (segment === '..' || encoder.encode(segment).byteLength > BATAS_SEGMEN_VFS) return false;
    }
    return true;
  }

  normalize(path: string): string {
    const parts = path.split('/').filter((p) => p.length > 0 && p !== '.');
    const resolved: string[] = [];
    for (const part of parts) {
      if (part === '..') {
        if (resolved.length > 0) resolved.pop();
      } else {
        resolved.push(part);
      }
    }
    return '/' + resolved.join('/');
  }

  /**
   * Cari filesystem dan relpath yang cocok dengan path yang diberikan.
   */
  resolve(path: string): { fs: IFileSystem; relPath: string } | null {
    // Resolusi inti hanya menerima jalur absolut yang sudah lolos validasi.
    if (!this.isSafeAbsolutePath(path)) return null;
    const norm = this.normalize(path);
    for (const mount of this.mounts) {
      if (norm === mount.prefix) {
        return { fs: mount.fs, relPath: '/' };
      }
      if (mount.prefix === '/' && norm.startsWith('/')) {
        return { fs: mount.fs, relPath: norm };
      }
      if (norm.startsWith(mount.prefix + '/')) {
        const sub = norm.slice(mount.prefix.length);
        return { fs: mount.fs, relPath: sub.startsWith('/') ? sub : '/' + sub };
      }
    }
    return null;
  }

  /**
   * Buka berkas dalam tabel descriptor milik proses. processId wajib berasal
   * dari scheduler/kernel, bukan dari argumen yang dikirim ruang pengguna.
   * Nilai default 0 dipertahankan hanya untuk kompatibilitas pemanggil lama.
   */
  open(path: string, mode: FileMode = 'r', processId = 0): FileDescriptor {
    if (mode !== 'r' && mode !== 'w' && mode !== 'rw' && mode !== 'a') return -1;
    const handles = this.handlesFor(processId, true);
    if (!handles) return -1;
    const res = this.resolve(path);
    if (!res) return -1;

    let meta = res.fs.lookup(res.relPath);
    const alreadyExisted = meta !== null;
    if (!meta) {
      if (mode === 'w' || mode === 'rw' || mode === 'a') {
        const created = res.fs.create(res.relPath, 'regular');
        if (!created) return -1;
        meta = res.fs.lookup(res.relPath);
      } else {
        return -1;
      }
    }
    if (!meta || meta.type !== 'regular') return -1;

    const fd = this.nextFd.get(processId) ?? 3;
    if (!Number.isSafeInteger(fd) || fd < 3 || fd >= Number.MAX_SAFE_INTEGER) return -1;
    // Mode w memiliki semantik truncate: isi lama dikosongkan saat open,
    // bukan sekadar menimpa byte dari offset nol dan menyisakan ekor berkas.
    if (mode === 'w' && alreadyExisted && !res.fs.truncate?.(res.relPath)) return -1;
    this.nextFd.set(processId, fd + 1);
    handles.set(fd, {
      ownerProcessId: processId,
      fd,
      path: this.normalize(path),
      mode,
      fs: res.fs,
      offset: 0,
    });
    return fd;
  }

  /** Bentuk eksplisit untuk pemanggil kernel yang telah memperoleh PID tepercaya. */
  openForProcess(processId: number, path: string, mode: FileMode = 'r'): FileDescriptor {
    return this.open(path, mode, processId);
  }

  close(fd: FileDescriptor, processId = 0): boolean {
    const handles = this.handlesFor(processId);
    if (!handles || !handles.has(fd)) return false;
    return handles.delete(fd);
  }

  closeForProcess(processId: number, fd: FileDescriptor): boolean {
    return this.close(fd, processId);
  }

  /** Tutup seluruh descriptor ketika proses berakhir; mencegah kebocoran handle. */
  closeAllForProcess(processId: number): number {
    const handles = this.handlesFor(processId);
    if (!handles) return 0;
    const closed = handles.size;
    this.openFiles.delete(processId);
    this.nextFd.delete(processId);
    return closed;
  }

  read(fd: FileDescriptor, length: number, processId = 0): Uint8Array | null {
    if (!Number.isSafeInteger(length) || length < 0 || length > BATAS_OPERASI_VFS) return null;
    const handle = this.handlesFor(processId)?.get(fd);
    if (!handle || handle.ownerProcessId !== processId) return null;
    if (handle.mode === 'w') return null;
    const res = this.resolve(handle.path);
    if (!res || res.fs !== handle.fs) return null;
    const chunk = res.fs.read(res.relPath, handle.offset, length);
    if (chunk) handle.offset += chunk.byteLength;
    return chunk;
  }

  readForProcess(processId: number, fd: FileDescriptor, length: number): Uint8Array | null {
    return this.read(fd, length, processId);
  }

  write(fd: FileDescriptor, data: Uint8Array, processId = 0): number {
    if (!(data instanceof Uint8Array) || data.byteLength > BATAS_OPERASI_VFS) return -1;
    const handle = this.handlesFor(processId)?.get(fd);
    if (!handle || handle.ownerProcessId !== processId) return -1;
    if (handle.mode === 'r') return -1;
    const res = this.resolve(handle.path);
    if (!res || res.fs !== handle.fs) return -1;
    // Mode append selalu menulis di EOF, meskipun descriptor telah dipakai membaca atau seek.
    if (handle.mode === 'a') {
      const meta = res.fs.lookup(res.relPath);
      if (!meta) return -1;
      handle.offset = meta.size;
    }
    const written = res.fs.write(res.relPath, handle.offset, data);
    if (written > 0) handle.offset += written;
    return written;
  }

  writeForProcess(processId: number, fd: FileDescriptor, data: Uint8Array): number {
    return this.write(fd, data, processId);
  }

  seek(fd: FileDescriptor, offset: number, whence: 'set' | 'cur' | 'end', processId = 0): number {
    if (!Number.isSafeInteger(offset) || !['set', 'cur', 'end'].includes(whence)) return -1;
    const handle = this.handlesFor(processId)?.get(fd);
    if (!handle || handle.ownerProcessId !== processId) return -1;
    const res = this.resolve(handle.path);
    if (!res || res.fs !== handle.fs) return -1;
    const meta = res.fs.lookup(res.relPath);
    const size = meta ? meta.size : 0;
    let target = handle.offset;
    if (whence === 'set') target = offset;
    else if (whence === 'cur') target = handle.offset + offset;
    else if (whence === 'end') target = size + offset;
    if (!Number.isSafeInteger(target) || target < 0) return -1;
    handle.offset = target;
    return handle.offset;
  }

  seekForProcess(processId: number, fd: FileDescriptor, offset: number, whence: 'set' | 'cur' | 'end'): number {
    return this.seek(fd, offset, whence, processId);
  }

  stat(path: string): FileMetadata | null {
    const res = this.resolve(path);
    if (!res) return null;
    return res.fs.stat(res.relPath);
  }

  mkdir(path: string, permissions = 0o755): boolean {
    if (!Number.isSafeInteger(permissions) || permissions < 0 || permissions > 0o7777) return false;
    const res = this.resolve(path);
    if (!res || res.relPath === '/') return false;
    return res.fs.create(res.relPath, 'directory', permissions);
  }

  /**
   * Hapus direktori kosong secara eksplisit. Berbeda dari unlink, operasi ini
   * tidak pernah menghapus berkas reguler dan tidak pernah menghapus root.
   */
  rmdir(path: string): boolean {
    const res = this.resolve(path);
    if (!res || res.relPath === '/') return false;
    const metadata = res.fs.stat(res.relPath);
    if (!metadata || metadata.type !== 'directory') return false;
    const normalizedPath = this.normalize(path);
    if (this.hasOpenHandlesAtOrBelow(res.fs, normalizedPath)) return false;
    const entries = res.fs.readdir(res.relPath);
    if (!entries || entries.length !== 0) return false;
    return res.fs.remove(res.relPath);
  }

  /** Periksa descriptor aktif untuk seluruh mount yang memakai instance filesystem ini. */
  private hasOpenHandlesForFileSystem(fs: IFileSystem): boolean {
    for (const handles of this.openFiles.values()) {
      for (const handle of handles.values()) {
        if (handle.fs === fs) return true;
      }
    }
    return false;
  }

  /**
   * Periksa apakah jalur memiliki descriptor terbuka pada filesystem yang sama.
   * Pemeriksaan prefix juga melindungi seluruh isi direktori.
   */
  private hasOpenHandlesAtOrBelow(fs: IFileSystem, normalizedPath: string): boolean {
    for (const handles of this.openFiles.values()) {
      for (const handle of handles.values()) {
        if (handle.fs !== fs) continue;
        if (handle.path === normalizedPath || handle.path.startsWith(normalizedPath + '/')) {
          return true;
        }
      }
    }
    return false;
  }

  /**
   * unlink hanya menghapus berkas reguler. Berkas yang masih terbuka ditolak
   * sampai seluruh proses menutup descriptor-nya.
   */
  unlink(path: string): boolean {
    const res = this.resolve(path);
    if (!res || res.relPath === '/') return false;
    const metadata = res.fs.stat(res.relPath);
    if (!metadata || metadata.type !== 'regular') return false;
    const normalizedPath = this.normalize(path);
    if (this.hasOpenHandlesAtOrBelow(res.fs, normalizedPath)) return false;
    return res.fs.remove(res.relPath);
  }

  /** Pindahkan entri tanpa menyalin data; hanya didukung dalam satu filesystem yang sama. */
  rename(sourcePath: string, destinationPath: string): boolean {
    const source = this.resolve(sourcePath);
    const destination = this.resolve(destinationPath);
    if (!source || !destination || source.fs !== destination.fs || !source.fs.rename) return false;
    if (source.relPath === '/' || destination.relPath === '/') return false;
    const sourceNormalized = this.normalize(sourcePath);
    const destinationNormalized = this.normalize(destinationPath);
    if (sourceNormalized === destinationNormalized) return false;
    const moved = source.fs.rename(source.relPath, destination.relPath);
    if (!moved) return false;

    // Descriptor terbuka tetap menunjuk entri yang sama setelah rename/move.
    // Untuk direktori, perbarui juga seluruh jalur descriptor di bawahnya.
    for (const handles of this.openFiles.values()) {
      for (const handle of handles.values()) {
        if (handle.fs !== source.fs) continue;
        if (handle.path === sourceNormalized) {
          handle.path = destinationNormalized;
        } else if (handle.path.startsWith(sourceNormalized + '/')) {
          handle.path = destinationNormalized + handle.path.slice(sourceNormalized.length);
        }
      }
    }
    return true;
  }

  readdir(path: string): DirectoryEntry[] | null {
    const res = this.resolve(path);
    if (!res) return null;
    return res.fs.readdir(res.relPath);
  }

  getOpenHandlesCount(processId?: number): number {
    if (processId !== undefined) return this.handlesFor(processId)?.size ?? 0;
    let total = 0;
    for (const handles of this.openFiles.values()) total += handles.size;
    return total;
  }
}
